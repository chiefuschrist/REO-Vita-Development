import unittest
from repo_checks import content_problem, missing_links, path_problem


class RepositoryChecks(unittest.TestCase):
    def test_paths(self):
        for path in ("local/game.cpp", "upstream/reference/source.h", "a/build-release/x",
                     "imports/a/third_party/sse2neon/h.h", "game.ISO", ".env.local", "a/id_rsa"):
            with self.subTest(path=path):
                self.assertIsNotNone(path_problem(path))
        for path in ("diagnostics/gs-worker/probe.cpp", "LICENSES/REO-upstream-MIT.txt",
                     "research/TEMPLATE.md", "migration/SHA256SUMS"):
            self.assertIsNone(path_problem(path))

    def test_content(self):
        for raw in (b"\0data", b"\xff", b"x" * (1024 * 1024 + 1),
                    b"-----BEGIN " + b"PRIVATE KEY-----",
                    b"gh" + b"p_" + b"x" * 36,
                    b"https://user:" + b"password@example.invalid"):
            self.assertIsNotNone(content_problem(raw))
        self.assertIsNone(content_problem(b"SHA-256 digest and normal source code\n"))

    def test_links(self):
        paths = {"README.md", "docs/a.md", "docs/b.md"}
        self.assertEqual(missing_links("docs/a.md", "[ok](b.md#heading) [root](../README.md) [web](https://example.invalid)", paths), [])
        self.assertEqual(len(missing_links("docs/a.md", "[bad](missing.md) [escape](../../outside)", paths)), 2)
        fence = "\x60" * 3
        self.assertEqual(missing_links("docs/a.md", f"{fence}\n[x](missing.md)\n{fence}", paths), [])


if __name__ == "__main__":
    unittest.main()
