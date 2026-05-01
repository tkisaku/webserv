# -----------------------------------------------------------------------------
# Colors
# -----------------------------------------------------------------------------
PURPLE  = \033[38;5;141m
GREEN   = \033[38;5;46m
YELLOW  = \033[38;5;226m
RED     = \033[38;5;196m
CYAN    = \033[38;5;51m
RESET   = \033[0m
BOLD    = \033[1m
CLEAR   = \r\033[K


# -----------------------------------------------------------------------------
# Print
# -----------------------------------------------------------------------------
print_finished:
	@printf "${CLEAR}${GREEN}✔${RESET} [${PURPLE}${BOLD}$(TARGET)${RESET}] built successfully.\n"

print_compiling:
	@printf "${CLEAR}${GREEN}•${RESET} Compiling ${BOLD}$(FILE)${RESET}...\n"

print_linking:
	@printf "${CLEAR}${CYAN}⧖${RESET} Linking ${BOLD}$(TARGET)${RESET}...\n"

print_running:
	@printf "${CLEAR}${GREEN}▶${RESET} Running ${BOLD}$(TARGET)${RESET}...\n"

print_cleaning:
	@printf "${CLEAR}${YELLOW}✗${RESET} Cleaning ${BOLD}$(TARGET)${RESET}...\n"
