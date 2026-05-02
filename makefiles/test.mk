# --- TEST ---
GTEST_CLONE_DIR = libs/googletest
GTEST_VERSION   = v1.14.0
GTEST_REPO      = https://github.com/google/googletest.git
GTEST_DIR       = $(GTEST_CLONE_DIR)/googletest
GTEST_FLAGS     = -I$(GTEST_DIR)/include -I$(GTEST_DIR) -pthread
GTEST_SRCS      = $(GTEST_DIR)/src/gtest-all.cc $(GTEST_DIR)/src/gtest_main.cc

TEST_NAME    = test_runner
TEST_FLAGS   = $(filter-out -std=c++98 -pedantic-errors, $(CXXFLAGS)) -std=c++17 -I $(INCDIRS)

SRC_OBJS_NO_MAIN = $(filter-out %/main.o, $(patsubst %.cpp, $(OBJDIR)/%.o, $(SRCS)))

TEST_OBJS    = $(patsubst %.cpp, $(OBJDIR)/%.o, $(TEST_SRCS)) \
               $(SRC_OBJS_NO_MAIN) \
               $(patsubst %.cc,  $(OBJDIR)/%.o, $(GTEST_SRCS))

test_all: $(TEST_NAME)

test: $(TEST_NAME)
	@$(MAKE) --no-print-directory print_running TARGET=$(TEST_NAME)
	./$(TEST_NAME)

test_clean:
	@$(MAKE) --no-print-directory print_cleaning TARGET="test object files"
	@$(RM) $(TEST_OBJS)

test_fclean: test_clean
	@$(RM) $(TEST_NAME)
	@$(MAKE) --no-print-directory print_cleaning TARGET=$(TEST_NAME)

test_re: test_fclean test_all

$(GTEST_CLONE_DIR):
	git clone --depth 1 --branch $(GTEST_VERSION) \
		$(GTEST_REPO) $(GTEST_CLONE_DIR)

$(TEST_NAME): $(TEST_OBJS)
	$(CXX) $(TEST_FLAGS) $(GTEST_FLAGS) $^ -o $@
	@$(MAKE) --no-print-directory print_finished TARGET=$(TEST_NAME)

$(patsubst %.cpp, $(OBJDIR)/%.o, $(TEST_SRCS)): $(OBJDIR)/%.o: %.cpp | $(GTEST_CLONE_DIR)
	@mkdir -p $(dir $@)
	@$(MAKE) --no-print-directory print_compiling FILE=$<
	$(CXX) $(TEST_FLAGS) $(GTEST_FLAGS) -c $< -o $@

$(patsubst %.cc, $(OBJDIR)/%.o, $(GTEST_SRCS)): $(OBJDIR)/%.o: %.cc | $(GTEST_CLONE_DIR)
	@mkdir -p $(dir $@)
	@$(MAKE) --no-print-directory print_compiling FILE=$<
	$(CXX) $(TEST_FLAGS) $(GTEST_FLAGS) -c $< -o $@
