#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (HWT) Hardware Tools
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Hardware Tools script
#*******************************************************************************

"""Small two-layer grid autorouter (A* with per-net-pair clearances)."""
import heapq
import math

F, B = 0, 1
SQRT2 = math.sqrt(2)


class Shape:
    """Copper item or obstacle: rect (cx, cy, hw, hh), circle (cx, cy, r) or segment (x1, y1, x2, y2, hw)."""

    def __init__(self, net, layers, kind, *geom):
        self.net = net
        self.layers = layers
        self.kind = kind
        self.geom = geom

    def bbox(self, grow):
        g = self.geom
        if self.kind == "rect":
            return g[0] - g[2] - grow, g[1] - g[3] - grow, g[0] + g[2] + grow, g[1] + g[3] + grow
        if self.kind == "circle":
            r = g[2] + grow
            return g[0] - r, g[1] - r, g[0] + r, g[1] + r
        r = g[4] + grow
        return min(g[0], g[2]) - r, min(g[1], g[3]) - r, max(g[0], g[2]) + r, max(g[1], g[3]) + r


class Router:
    def __init__(self, width, height, grid, clearance_fn, edge_margin=0.5, slots=()):
        self.g = grid
        self.nx = int(round(width / grid)) + 1
        self.ny = int(round(height / grid)) + 1
        self.width, self.height = width, height
        self.clearance = clearance_fn
        self.edge_margin = edge_margin
        self.slots = slots
        self.shapes = []
        self.keepouts = []

    def _kept_out(self, x, y, layers, grow):
        for k in self.keepouts:
            cx, cy, hw, hh = k.geom
            if set(layers) & set(k.layers) and abs(x - cx) < hw + grow and abs(y - cy) < hh + grow:
                return True
        return False

    def _paint(self, grid, shape, grow):
        g, nx, ny = self.g, self.nx, self.ny
        x0, y0, x1, y1 = shape.bbox(grow)
        i0, i1 = max(0, int(math.ceil(x0 / g))), min(nx - 1, int(x1 / g))
        j0, j1 = max(0, int(math.ceil(y0 / g))), min(ny - 1, int(y1 / g))
        s = shape.geom
        for j in range(j0, j1 + 1):
            y = j * g
            row = j * nx
            if shape.kind == "rect":
                dy = max(abs(y - s[1]) - s[3], 0.0)
                if dy >= grow:
                    continue
                reach = s[2] + math.sqrt(grow * grow - dy * dy)
                a, b = max(i0, int((s[0] - reach) / g) + 1), min(i1, int(math.ceil((s[0] + reach) / g)) - 1)
            elif shape.kind == "circle":
                r = s[2] + grow
                if abs(y - s[1]) >= r:
                    continue
                reach = math.sqrt(r * r - (y - s[1]) ** 2)
                a, b = max(i0, int((s[0] - reach) / g) + 1), min(i1, int(math.ceil((s[0] + reach) / g)) - 1)
            else:
                ax, ay, bx, by, hw = s
                vx, vy = bx - ax, by - ay
                length2 = vx * vx + vy * vy
                r2 = (hw + grow) ** 2
                for i in range(i0, i1 + 1):
                    px, py = i * g - ax, y - ay
                    t = 0.0 if not length2 else max(0.0, min(1.0, (px * vx + py * vy) / length2))
                    if (px - t * vx) ** 2 + (py - t * vy) ** 2 < r2:
                        grid[row + i] = 1
                continue
            if b >= a:
                grid[row + a:row + b + 1] = b"\x01" * (b - a + 1)

    def _edge(self, grid, grow):
        g, nx, ny = self.g, self.nx, self.ny
        m = int(math.ceil((self.edge_margin + grow) / g))
        for j in range(ny):
            row = j * nx
            if j < m or j >= ny - m:
                grid[row:row + nx] = b"\x01" * nx
            else:
                grid[row:row + m] = b"\x01" * m
                grid[row + nx - m:row + nx] = b"\x01" * m
        for x0, y0, x1, y1 in self.slots:
            rect = Shape(None, (F, B), "rect", (x0 + x1) / 2, (y0 + y1) / 2, (x1 - x0) / 2, (y1 - y0) / 2)
            self._paint(grid, rect, self.edge_margin + grow)

    def blocked_maps(self, net, width, via_dia, pads):
        size = self.nx * self.ny
        margin = self.g * 0.3
        track = [bytearray(size), bytearray(size)]
        via = bytearray(size)
        for layer in (F, B):
            self._edge(track[layer], width / 2)
        self._edge(via, via_dia / 2)
        for shape in self.shapes:
            if shape.net == net and net is not None:
                continue
            clear = self.clearance(net, shape.net)
            for layer in shape.layers:
                self._paint(track[layer], shape, width / 2 + clear + margin)
            self._paint(via, shape, via_dia / 2 + clear + margin)
        for pad in pads:
            self._paint(via, pad, via_dia / 2 + 0.1)
        for keepout in self.keepouts:
            for layer in keepout.layers:
                self._paint(track[layer], keepout, width / 2 + 0.01)
            self._paint(via, keepout, via_dia / 2 + 0.01)
        return track, via

    def cells_in(self, shape, width):
        """Grid nodes that lie safely inside a pad (and outside keepouts), on each of its layers."""
        g = self.g
        cx, cy = shape.geom[0], shape.geom[1]
        if shape.kind == "rect":
            full_w, full_h = shape.geom[2], shape.geom[3]
        else:
            full_w = full_h = shape.geom[2]
        for shrink in (0.6, 1.0):
            hw, hh = full_w * shrink, full_h * shrink
            out = []
            for j in range(int(math.ceil((cy - hh) / g)), int((cy + hh) / g) + 1):
                for i in range(int(math.ceil((cx - hw) / g)), int((cx + hw) / g) + 1):
                    out.append((i, j))
            if not out:
                out = [(int(round(cx / g)), int(round(cy / g)))]
            cells = [(layer, j * self.nx + i) for layer in shape.layers for i, j in out
                     if 0 <= i < self.nx and 0 <= j < self.ny
                     and not self._kept_out(i * g, j * g, (layer,), width / 2 + 0.01)]
            if cells:
                break
        return cells

    def search(self, sources, targets, track, via, via_cost, soft=None):
        """A* from any source node to any target node. `soft` adds a cost for crossing other routes."""
        nx, ny, size = self.nx, self.ny, self.nx * self.ny
        if not targets:
            return None
        goal = {layer * size + c for layer, c in targets}
        ti = [c % nx for _, c in targets]
        tj = [c // nx for _, c in targets]
        bx0, bx1, by0, by1 = min(ti), max(ti), min(tj), max(tj)

        def h(c):
            i, j = c % nx, c // nx
            dx = bx0 - i if i < bx0 else (i - bx1 if i > bx1 else 0)
            dy = by0 - j if j < by0 else (j - by1 if j > by1 else 0)
            return dx + dy + (SQRT2 - 2) * min(dx, dy)

        soft_track, soft_via, history, penalty = soft
        cost = {}
        parent = {}
        heap = []
        for layer, c in sources:
            n = layer * size + c
            cost[n] = 0.0
            heapq.heappush(heap, (h(c), 0.0, n, -1))
        steps = ((1, 0, 1.0), (-1, 0, 1.0), (0, 1, 1.0), (0, -1, 1.0),
                 (1, 1, SQRT2), (1, -1, SQRT2), (-1, 1, SQRT2), (-1, -1, SQRT2))
        while heap:
            _, d, n, heading = heapq.heappop(heap)
            if d > cost[n]:
                continue
            if n in goal:
                path = [n]
                while n in parent:
                    n = parent[n]
                    path.append(n)
                return [(p // size, p % size) for p in reversed(path)]
            layer, c = divmod(n, size)
            i, j = c % nx, c // nx
            moves = []
            blocked, crowded = track[layer], soft_track[layer]
            for k, (di, dj, w) in enumerate(steps):
                a, b = i + di, j + dj
                if 0 <= a < nx and 0 <= b < ny:
                    m = b * nx + a
                    if blocked[m]:
                        continue
                    if heading >= 0 and heading != k:
                        w += 0.2
                    if crowded[m]:
                        w += penalty + history[layer * size + m]
                    moves.append((layer * size + m, m, w, k))
            other = 1 - layer
            if not via[c] and not track[other][c]:
                w = via_cost
                if soft_via[c]:
                    w += penalty * 3 + history[layer * size + c] + history[other * size + c]
                moves.append((other * size + c, c, w, -1))
            for m, mc, w, k in moves:
                nd = d + w
                if nd < cost.get(m, 1e18):
                    cost[m] = nd
                    parent[m] = n
                    heapq.heappush(heap, (nd + h(mc), nd, m, k))
        return None

    def route_net(self, net, pads, width, via_dia, via_cost, maps, soft):
        """Connect all pads of a net. Returns (segments, vias, paths) or None if impossible."""
        g, nx = self.g, self.nx
        track, via = maps

        def usable(pad):
            cells = self.cells_in(pad, width)
            return [(l, c) for l, c in cells if not track[l][c]] or cells

        remaining = list(pads[1:])
        tree = usable(pads[0])
        centres = {cell: pads[0] for cell in tree}
        segments, vias, paths = [], [], []

        def xy(c):
            return round((c % nx) * g, 4), round((c // nx) * g, 4)

        def add_centre(points, at, layer, pad):
            centre = (pad.geom[0], pad.geom[1])
            if not self._kept_out(centre[0], centre[1], (layer,), width / 2):
                points.insert(at, (layer, centre))

        while remaining:
            targets = {}
            for pad in remaining:
                for cell in self.cells_in(pad, width):
                    targets[cell] = pad
            path = self.search(tree, list(targets), track, via, via_cost, soft)
            if path is None:
                self.unreached = [(p.geom[0], p.geom[1]) for p in remaining]
                return None
            start, end = path[0], path[-1]
            hit = targets[end]
            points = [(start[0], xy(start[1]))]
            for k in range(1, len(path) - 1):
                (l0, c0), (l1, c1), (l2, c2) = path[k - 1], path[k], path[k + 1]
                if l0 != l1 or l1 != l2 or c1 - c0 != c2 - c1:
                    points.append((l1, xy(c1)))
            if len(path) > 1:
                points.append((end[0], xy(end[1])))
            if start in centres:
                add_centre(points, 0, start[0], centres[start])
            add_centre(points, len(points), end[0], hit)
            for (l0, p0), (l1, p1) in zip(points, points[1:]):
                if l0 != l1:
                    vias.append(p0)
                elif p0 != p1:
                    segments.append((l0, p0, p1))
            paths.append(path)
            tree = tree + path
            for cell in usable(hit):
                centres[cell] = hit
                tree.append(cell)
            remaining.remove(hit)
        return segments, vias, paths

    def _stamper(self, radius):
        """Return a function that paints a disk of `radius` mm around a grid cell."""
        nx, ny = self.nx, self.ny
        r = radius / self.g
        spans = [(dj, int(math.sqrt(r * r - dj * dj))) for dj in range(-int(r), int(r) + 1) if abs(dj) < r]
        ones = b"\x01" * (2 * int(r) + 1)

        def stamp(grid, c):
            j, i = divmod(c, nx)
            for dj, hw in spans:
                jj = j + dj
                if 0 <= jj < ny:
                    a, b = max(i - hw, 0), min(i + hw, nx - 1)
                    grid[jj * nx + a:jj * nx + b + 1] = ones[:b - a + 1]

        return stamp

    def _paint_route(self, soft_track, soft_via, paths, own_width, other_width, via_dia, clear):
        """Mark where a new track or via of the current net would collide with an existing route."""
        margin = self.g * 0.3
        tt = self._stamper((own_width + other_width) / 2 + clear + margin)
        tv = self._stamper((via_dia + other_width) / 2 + clear + margin)
        vt = self._stamper((own_width + via_dia) / 2 + clear + margin)
        vv = self._stamper(via_dia + clear + margin)
        for path in paths:
            for k, (layer, c) in enumerate(path):
                tt(soft_track[layer], c)
                tv(soft_via, c)
                if k and path[k - 1][0] != layer:
                    vt(soft_track[0], c)
                    vt(soft_track[1], c)
                    vv(soft_via, c)

    def route_all(self, nets, widths, via_dia, via_cost, narrow, max_steps=1500, log=print):
        """Negotiated rip-up and reroute. nets: {name: [pad shapes]} -> {name: (segments, vias)}.

        A power net that cannot fit at its preferred width is necked down to `narrow`.
        The widths actually used are written back into `widths`.
        """
        size = self.nx * self.ny
        smd = [s for s in self.shapes if len(s.layers) == 1 and s.net is not None]

        def span(name):
            xs = [p.geom[0] for p in nets[name]]
            ys = [p.geom[1] for p in nets[name]]
            return max(xs) - min(xs) + max(ys) - min(ys)

        for name, pads in nets.items():
            if widths[name] > narrow and not all(self.cells_in(p, widths[name]) for p in pads):
                widths[name] = narrow
                log("  necking %s down to %.2f mm to clear a footprint keepout" % (name, narrow))

        queue = sorted((n for n in nets if len(nets[n]) > 1), key=lambda n: (-widths[n], span(n)))
        routes, maps = {}, {}
        history = [0.0] * (2 * size)
        steps = 0
        while queue:
            steps += 1
            if steps > max_steps:
                raise RuntimeError("routing did not converge; adjust placement: %s" % queue)
            net = queue.pop(0)
            if (net, widths[net]) not in maps:
                maps[(net, widths[net])] = self.blocked_maps(net, widths[net], via_dia, smd)
            soft_track, soft_via = [bytearray(size), bytearray(size)], bytearray(size)
            for other, route in routes.items():
                self._paint_route(soft_track, soft_via, route[2], widths[net], widths[other], via_dia,
                                  self.clearance(net, other))
            routed = self.route_net(net, nets[net], widths[net], via_dia, via_cost, maps[(net, widths[net])],
                                    (soft_track, soft_via, history, 12.0))
            if routed is None:
                if widths[net] <= narrow:
                    raise RuntimeError("no path for %s, unreached pads %s" % (net, self.unreached))
                widths[net] = narrow
                log("  necking %s down to %.2f mm" % (net, narrow))
                queue.insert(0, net)
                continue

            cells = [n for path in routed[2] for n in path]
            via_cells = [path[k][1] for path in routed[2] for k in range(1, len(path))
                         if path[k][0] != path[k - 1][0]]
            clashes = [(l, c) for l, c in cells if soft_track[l][c]] + [
                (l, c) for c in via_cells if soft_via[c] for l in (0, 1)]
            if clashes:
                for l, c in clashes:
                    history[l * size + c] += 3.0
                for other in list(routes):
                    ct, cv = [bytearray(size), bytearray(size)], bytearray(size)
                    self._paint_route(ct, cv, routes[other][2], widths[net], widths[other], via_dia,
                                      self.clearance(net, other))
                    if any(ct[l][c] for l, c in cells) or any(cv[c] for c in via_cells):
                        del routes[other]
                        queue.append(other)
            routes[net] = routed
        log("  converged after %d routing steps" % steps)
        return {net: (self._prune(r[0], r[1], nets[net]), r[1]) for net, r in routes.items()}

    def _prune(self, segments, vias, pads):
        """Drop stubs whose free end touches nothing."""
        segments = list(dict.fromkeys(segments))

        def on_segment(point, seg):
            (ax, ay), (bx, by) = seg[1], seg[2]
            cross = (bx - ax) * (point[1] - ay) - (by - ay) * (point[0] - ax)
            return abs(cross) < 1e-6 and min(ax, bx) - 1e-6 <= point[0] <= max(ax, bx) + 1e-6 \
                and min(ay, by) - 1e-6 <= point[1] <= max(ay, by) + 1e-6

        def anchored(point, layer, own):
            if point in vias:
                return True
            for pad in pads:
                cx, cy = pad.geom[0], pad.geom[1]
                hw = pad.geom[2]
                hh = pad.geom[3] if pad.kind == "rect" else hw
                if layer in pad.layers and abs(point[0] - cx) <= hw and abs(point[1] - cy) <= hh:
                    return True
            return any(s is not own and s[0] == layer and on_segment(point, s) for s in segments)

        changed = True
        while changed:
            changed = False
            for seg in segments:
                layer, p0, p1 = seg
                carries_branch = any(
                    s is not seg and s[0] == layer and any(on_segment(p, seg) and p not in (p0, p1) for p in s[1:])
                    for s in segments)
                if not carries_branch and not (anchored(p0, layer, seg) and anchored(p1, layer, seg)):
                    segments.remove(seg)
                    changed = True
                    break

        # KiCad only recognises joins at track ends, so split tracks where another one tees in.
        ends = {(s[0], p) for s in segments for p in s[1:]}
        split = []
        for layer, p0, p1 in segments:
            seg = (layer, p0, p1)
            inner = sorted((p for l, p in ends if l == layer and p not in (p0, p1) and on_segment(p, seg)),
                           key=lambda p: (p[0] - p0[0]) ** 2 + (p[1] - p0[1]) ** 2)
            points = [p0] + inner + [p1]
            split += [(layer, a, b) for a, b in zip(points, points[1:])]
        return split
