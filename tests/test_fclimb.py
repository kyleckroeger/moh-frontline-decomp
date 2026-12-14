"""The form climber's source model: moves must keep the arithmetic, and a changed result must be refused."""
import random, sys, unittest
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "research/tools/alloc"))
import srcforms

BODY = """
    float const b = q.y;
    float n = x * b - y * q.x;
    float s = x * q.x + y * b;
    n += s * z;
    x = n;
    y = s;
"""


def opts(**kw):
    o = {"live": set(), "mem": {"x", "y", "z"}, "vec": set(), "noalias": {"q"}, "dead": set(), "helpers": {}, "wrap": {},
         "taken": set(), "maxdecl": 20, "moves": None, "spell": [".d.c.C"], "vops": {"+="}}
    o["helpers"]["Mul"] = (("a", "b"), srcforms.P("a*b", set()).ex()); o["wrap"]["*"] = "Mul"
    o.update(kw); return o


def result(text, **kw):
    """the stored values, comparable across calls that share one opts"""
    return srcforms.symb(srcforms.parse_region(text, kw["o"]))[:2]


class SourceForms(unittest.TestCase):
    def test_equal_forms(self):
        o = opts(); a = result("x = y * z + q.x;", o=o)
        for t in ("float t = z; x = q.x + t * y;", "float t; t = y; t *= z; t += q.x; x = t;", "float t = Mul(z, y); x = t + q.x;"):
            self.assertEqual(a, result(t, o=o), t)

    def test_changed_arithmetic_is_refused(self):
        o = opts(); a = result("x = y + z + q.x;", o=o)
        for t in ("x = y + (z + q.x);", "x = y + z - q.x;", "x = y + z;", "x = y + z + q.y;"):
            self.assertNotEqual(a, result(t, o=o), t)

    def test_store_order_and_aliases(self):
        o = opts()
        self.assertNotEqual(result("x = y; z = x;", o=o), result("z = x; x = y;", o=o))
        o = opts(noalias=set())       # q may be *this: a read moved over a store of another base is refused
        self.assertNotEqual(result("x = y; z = q.x;", o=o), result("float t = q.x; x = y; z = t;", o=o))

    def test_random_moves_render_back_to_the_same_value(self):
        o = opts(); r = srcforms.parse_region(BODY, o); ref = srcforms.symb(r)[:2]; rng = random.Random(5); kept = 0
        kinds = [k for k in srcforms.ALL if k not in ("vec", "scalar", "spell")]
        for _ in range(3000):
            c = srcforms.mutate(r, rng, kinds)
            if c is None or srcforms.symb(c)[:2] != ref: continue
            kept += 1; r = c
            again = srcforms.parse_region(srcforms.render(c, "    "), o)
            self.assertEqual(ref, srcforms.symb(again)[:2], srcforms.render(c, ""))
        self.assertGreater(kept, 300)


if __name__ == "__main__":
    unittest.main()
