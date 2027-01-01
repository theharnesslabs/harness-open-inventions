# The commands in CLAUDE.md. One that isn't built yet says which milestone builds it, and fails.
.PHONY: setup validate unknowns tinker cad firmware test site check
RUN := uv run --no-sync python -m

setup:      ## Install dependencies
	uv sync
validate:   ## Check all project, run and proof data
	$(RUN) tools.validate
unknowns:   ## Refresh the generated part of every UNKNOWNS.md
	$(RUN) tools.unknowns
test:       ## Run all software tests
	uv run --no-sync ruff check .
	uv run --no-sync mypy
	uv run --no-sync pytest
check: validate test
tinker cad firmware:
	@$(RUN) tools.not_built $@ "$(PROJECT)"
site:
	@$(RUN) tools.not_built site
