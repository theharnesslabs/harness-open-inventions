# The commands in CLAUDE.md. Two of them live somewhere else, and say where.
.PHONY: setup validate unknowns settings tinker cad firmware test site check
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
cad:        ## Build a project's printed parts: PROJECT=10-refit [SET="gap_mm=18"] [LIST=1]
	$(RUN) tools.cad $(or $(PROJECT),none) $(if $(LIST),--list) $(if $(ONLY),--only $(ONLY)) --set $(SET)
settings:   ## Copy the CAD programs' settings into project.json
	$(RUN) tools.settings
firmware:   ## Test and build a project's firmware: PROJECT=02-orbit [TESTS=1] [UPLOAD=1]
	@$(RUN) tools.firmware $(or $(PROJECT),none) $(if $(TESTS),--tests) $(if $(UPLOAD),--upload)
tinker site:
	@$(RUN) tools.elsewhere $@
