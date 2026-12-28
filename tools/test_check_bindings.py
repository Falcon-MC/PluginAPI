"""Regression tests for the CI parity check. No SDK or compiler required."""

from contextlib import redirect_stdout
import io
import unittest
from unittest.mock import patch

if __package__:
    from . import check_bindings as check
else:
    import check_bindings as check


class BindingTests(unittest.TestCase):
    def test_api_receivers_and_list_getters(self):
        source = check.code('''
            // api().missing()
            /* detail::api().missing(); */
            "https://example.org/api().missing()";
            other.missing(); api().missing == nullptr;
            detail::offers(&FalconServerApi::missing);
            detail::api().first(); api.second(); gApi->third();
            list(detail::api().count(), detail::api().getter);
        ''')
        self.assertEqual(check.api_calls(source, cpp=True), {"first", "second", "third", "count", "getter"})
        self.assertEqual(check.api_calls(source), {"first", "second", "count"})

    def test_wit_exports_cannot_supply_missing_imports(self):
        errors = []
        functions = check.wit_imports("""
            interface types { resource item; resource level; }
            interface server { execute-command: func(); execute-command: func(); }
            interface plugin { player-name: func(); }
            world falcon-plugin { import types; import server; export plugin; }
        """, errors)
        self.assertEqual(functions, {"[resource-drop]item", "execute-command"})
        self.assertIn("duplicate execute-command", errors[0])

    def test_event_ids_and_registrations(self):
        errors = []
        events = check.event_ids("native", """
            #define FALCON_EVENT_JOIN 1u
            #define FALCON_EVENT_QUIT 1u
        """, errors)
        check.check_events(events, {"JOIN": "2", "EXTRA": "3"}, """
            class JoinEvent { static constexpr FalconEventType TYPE = FALCON_EVENT_QUIT; };
            class QuitEvent { static constexpr FalconEventType TYPE = FALCON_EVENT_JOIN; };
        """, """
            class JoinEvent {}
            register(JoinEvent.class, FalconAbi.EVENT_JOIN, QuitEvent::new);
            register(JoinEvent.class, FalconAbi.EVENT_JOIN, JoinEvent::new);
        """, errors)
        for expected in ("duplicate 1", "unexpected EXTRA", "missing QUIT", "expected 1",
                         "JoinEvent bound to FALCON_EVENT_QUIT", "constructor QuitEvent",
                         "Java event: duplicate JOIN"):
            self.assertIn(expected, "\n".join(errors))

    def test_version_drift(self):
        header = "\n".join(f"#define FALCON_API_VERSION_{part} 9" for part in ("MAJOR", "MINOR", "PATCH"))
        errors = []
        check.check_versions(header, check.code("// package falcon:plugin@9.9.9;"), errors)
        for path in ("CMakeLists.txt", "java/pom.xml", "examples/java/HelloPlugin/pom.xml",
                     "java/HelloPlugin/plugin.json", "native/HelloPlugin/plugin.json", "falcon.wit"):
            self.assertIn(path, "\n".join(errors))

    def test_example_maven_dependency(self):
        original = check.read

        def changed(path):
            return original(path).replace("${falcon.api.version}", "0.0.0")

        errors = []
        with patch.object(check, "read", changed):
            check.check_versions(check.read(check.HEADER), check.code(check.read(check.ROOT / "wasm/falcon.wit")), errors)
        self.assertIn("pom.xml dependency", "\n".join(errors))

    def test_missing_bindings_in_real_sources(self):
        original = check.read

        def changed(path):
            source = original(path)
            if path.name in ("Player.hpp", "Player.java"):
                return source.replace("api().playerName(", "other.playerName(") + "\n// api().playerName()"
            if path.name == "falcon.wit":
                return source.replace("player-name: func(", "obsolete: func(")
            if path == check.HEADER:
                return source.replace("(*playerIsOperator)", "(*playerKick)")
            return source

        with patch.object(check, "read", changed), redirect_stdout(io.StringIO()) as output:
            self.assertEqual(check.main(), 1)
        for expected in ("duplicate playerKick", "unexpected obsolete", "falcon.wit: missing player-name",
                         "C++ wrapper: missing playerName", "Java API: missing playerName"):
            self.assertIn(expected, output.getvalue())


if __name__ == "__main__":
    unittest.main()
