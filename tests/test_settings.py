from __future__ import annotations

from tools.settings import entry


def test_each_kind_of_setting_is_described_for_the_website() -> None:
    assert entry("gap_mm", {"value": 20, "min": 10, "max": 40, "unit": "mm", "description": "UNCONFIRMED: measure it"}, "20") == {
        "name": "gap_mm", "default_or_rule": "20", "type": "number", "unit": "mm", "minimum": 10, "maximum": 40,
        "critical": True, "help": "UNCONFIRMED: measure it"}
    assert entry("style", {"value": "a", "choices": ["a", "b"], "description": "Look"}, "a")["type"] == "choice"
    assert entry("name_text", {"value": "Pip", "description": "Name"}, "Pip")["type"] == "text"
    assert entry("clip", {"value": True, "description": "Clip"}, "true")["type"] == "boolean"
