# The commands in CLAUDE.md. One that isn't built yet says which milestone builds it, and fails.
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
tinker firmware:
	@$(RUN) tools.not_built $@ "$(PROJECT)"
site:
	@$(RUN) tools.not_built site
