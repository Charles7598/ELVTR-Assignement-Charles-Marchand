"""Joint fitting for the Hero v2: places the UE5 Mannequin's joints inside the Meshy body (rotation pivots at the centre
of the limb's volume). Editor tooling only.
  - limbs: interior cross-sections (grid points inside the closed mesh, connected to the limb) perpendicular to the
    limb, a line fitted through their centres; elbow / knee where the two lines meet, wrist / ankle at the thinnest
    section near Manny's proportion
  - spine / neck / head: interior horizontal sections at Manny's heights (scaled to the body)
  - fingers: Manny's hand layout mapped into the fitted hand, then each finger is followed to its own tip on the mesh
    (curled claws) and its joints placed along that path with Manny's phalanx proportions
  - every other bone (twists, metacarpals, ik bones) follows its nearest fitted bone
The ref armature is the SK_Mannequin skeleton from an Unreal-exported FBX (scale applied: metres)."""
import heapq
import math

import bpy
from mathutils import Matrix, Vector
from mathutils.bvhtree import BVHTree
from mathutils.kdtree import KDTree

X = Vector((1, 0, 0))


class Body:
    def __init__(self, ob):
        self.ob = ob
        dg = bpy.context.evaluated_depsgraph_get()
        self.tree = BVHTree.FromObject(ob, dg)
        mw = ob.matrix_world
        self.verts = [mw @ v.co for v in ob.data.vertices]
        self.kd = KDTree(len(self.verts))
        for i, p in enumerate(self.verts):
            self.kd.insert(p, i)
        self.kd.balance()
        self.adj = [[] for _ in self.verts]
        for e in ob.data.edges:
            a, b = e.vertices
            self.adj[a].append(b); self.adj[b].append(a)

    def inside(self, p):
        hits, q = 0, p.copy()
        for _ in range(64):
            loc, n, i, d = self.tree.ray_cast(q, X)
            if loc is None:
                break
            hits += 1
            q = loc + X * 1e-5
        return hits % 2 == 1

    def section(self, center, normal, radius, step=0.004, seed=None):
        """Interior points of the plane section through `center` (normal `normal`), flood-filled from the inside cell
        nearest `seed` (default center). Returns (centroid, area m2, points)."""
        n = normal.normalized()
        u = n.orthogonal().normalized()
        v = n.cross(u).normalized()
        k = int(radius / step)
        cells = {}
        for i in range(-k, k + 1):
            for j in range(-k, k + 1):
                if i * i + j * j > k * k:
                    continue
                p = center + u * (i * step) + v * (j * step)
                if self.inside(p):
                    cells[(i, j)] = p
        if not cells:
            return None, 0.0, []
        s = seed if seed is not None else center
        start = min(cells, key=lambda c: (cells[c] - s).length)
        comp, stack = {start}, [start]
        while stack:
            i, j = stack.pop()
            for c in ((i + 1, j), (i - 1, j), (i, j + 1), (i, j - 1)):
                if c in cells and c not in comp:
                    comp.add(c); stack.append(c)
        pts = [cells[c] for c in comp]
        cen = sum(pts, Vector()) / len(pts)
        return cen, len(pts) * step * step, pts

    def geodesic_far(self, start_idx, allowed):
        """Dijkstra from a vertex over the allowed vertex set: distances and predecessors."""
        dist = {start_idx: 0.0}
        prev = {}
        h = [(0.0, start_idx)]
        while h:
            d, i = heapq.heappop(h)
            if d > dist.get(i, 1e9):
                continue
            for j in self.adj[i]:
                if j not in allowed:
                    continue
                nd = d + (self.verts[i] - self.verts[j]).length
                if nd < dist.get(j, 1e9):
                    dist[j] = nd; prev[j] = i
                    heapq.heappush(h, (nd, j))
        return dist, prev


def fit_line(points):
    c = sum(points, Vector()) / len(points)
    # principal direction by power iteration on the covariance
    cov = [[0.0] * 3 for _ in range(3)]
    for p in points:
        d = p - c
        for a in range(3):
            for b in range(3):
                cov[a][b] += d[a] * d[b]
    m = Matrix(cov)
    v = Vector((1, 1, 1)).normalized()
    for _ in range(50):
        v = (m @ v).normalized()
    return c, v


def closest_between(c1, d1, c2, d2):
    w = c1 - c2
    a, b, cc, d, e = d1.dot(d1), d1.dot(d2), d2.dot(d2), d1.dot(w), d2.dot(w)
    den = a * cc - b * b
    if abs(den) < 1e-9:
        return (c1 + c2) / 2
    s = (b * e - cc * d) / den
    t = (a * e - b * d) / den
    return ((c1 + d1 * s) + (c2 + d2 * t)) / 2


def limb_axis(body, a, c, radius, fracs, iterations=4):
    """Axis of a limb seeded by the segment a -> c: interior sections perpendicular to the current axis, flood-filled
    from the cell nearest the axis, a line through their centres, repeated. Returns (point, unit dir, centres)."""
    p0, d = a.copy(), (c - a).normalized()
    length = (c - a).length
    cens = []
    for _ in range(iterations):
        cens = []
        for f in fracs:
            p = p0 + d * (length * f)
            cen, area, _ = body.section(p, d, radius, seed=p)
            if cen is not None and (cen - p).length < radius:
                cens.append(cen)
        if len(cens) < 2:
            break
        cc, dd = fit_line(cens)
        if dd.dot(d) < 0:
            dd = -dd
        p0 = cc + dd * (a - cc).dot(dd)
        d = dd
    return p0, d, cens


def recentre(body, p, d, radius):
    cen, area, _ = body.section(p, d, radius, seed=p)
    return cen if cen is not None and (cen - p).length < radius else p


def limb(body, a, b, c, radius, log, name, end_window=(0.75, 1.15)):
    """Fits a limb seeded by Manny joints a (root) -> b (middle) -> c (end). The limb axis is fitted on the whole
    limb; the root stays at the seed's place along the axis, the end is the thinnest section in end_window (fractions
    of the seed length), the middle keeps Manny's proportion, then middle and end are re-centred in the volume.
    Returns fitted (a', b', c')."""
    length = (c - a).length
    p0, d, cens = limb_axis(body, a, c, radius, [0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8])
    root = p0
    best = None
    steps = 30
    for k in range(steps + 1):
        f = end_window[0] + (end_window[1] - end_window[0]) * k / steps
        p = p0 + d * (length * f)
        cen, area, _ = body.section(p, d, radius, seed=p)
        if cen is None or (cen - p).length > radius:
            continue
        if best is None or area < best[0]:
            best = (area, cen, f)
    end = best[1] if best else p0 + d * length
    f_mid = (b - a).dot(c - a) / (c - a).length_squared
    mid = recentre(body, root.lerp(end, f_mid), d, radius)
    log.append("%s: root %s mid %s end %s (axis secs %d, end at %.2f of seed, area %.4f)" % (
        name, fmt(root), fmt(mid), fmt(end), len(cens), best[2] if best else -1, best[0] if best else -1))
    return root, mid, end


def fmt(v):
    return "(%.3f,%.3f,%.3f)" % tuple(v)
