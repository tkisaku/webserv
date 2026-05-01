MK_DIR = makefiles

setup-lsp:
	./scripts/setup-lsp.sh

set-srcs:
	@echo "SRCS = \\" > $(MK_DIR)/srcs.mk
	@$(MAKE) --no-print-directory get-src-files >> $(MK_DIR)/srcs.mk
	@echo "" >> $(MK_DIR)/srcs.mk
	@echo "TEST_SRCS = \\" >> $(MK_DIR)/srcs.mk
	@$(MAKE) --no-print-directory get-test-files >> $(MK_DIR)/srcs.mk

get-src-files:
	@find ./src -not -type d -name '*.cpp' \
		| sed 's|^\./||' \
		| sort \
		| while read line; do echo $$line \\; done

get-test-files:
	@find ./tests -not -type d -name '*.cpp' \
		| sed 's|^\./||' \
		| sort \
		| while read line; do echo $$line \\; done
