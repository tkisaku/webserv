LINTDIR         = lint
HDRS            = $(shell find include -name '*.hpp')
LINT_TARGETS    = $(patsubst %.cpp, $(LINTDIR)/%.cpp, $(SRCS)) \
                  $(patsubst %.hpp, $(LINTDIR)/%.hpp, $(HDRS))

TIDY_FLAGS = $(shell ./scripts/echo-clangd.sh | grep '^\s*- "-I' | sed 's/^\s*- "//;s/"$$//')

setup-lsp:
	./scripts/echo-clangd.sh > .clangd

format:
	@find src include \( -name '*.cpp' -o -name '*.hpp' \) | xargs clang-format -i

$(patsubst %.cpp, $(LINTDIR)/%.cpp, $(SRCS)): $(LINTDIR)/%.cpp: %.cpp
	clang-tidy $(if $(FIX),--fix,) $< -- -std=c++98 -I$(INCDIRS) $(TIDY_FLAGS)

$(patsubst %.hpp, $(LINTDIR)/%.hpp, $(HDRS)): $(LINTDIR)/%.hpp: %.hpp
	clang-tidy $(if $(FIX),--fix,) $< -- -std=c++98 -I$(INCDIRS) $(TIDY_FLAGS)

lint: $(LINT_TARGETS)

lint-fix:
	$(MAKE) FIX=1 lint

.PHONY: setup-lsp format lint lint-fix $(LINT_TARGETS)
