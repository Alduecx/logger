# Compiler and flags
CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -Wpedantic -O2 -fPIC -MMD -MP
LDFLAGS  := -shared

# Dirs
SRC_DIR   := src
INC_DIR   := include
APP_DIR   := app
BUILD_DIR := build
LIB_DIR   := $(BUILD_DIR)/lib
BIN_DIR   := $(BUILD_DIR)/bin

# Names
LIB_NAME  := liblogger.so
APP_NAME  := logger_app

# Files
LIB_SRC   := $(SRC_DIR)/logger.cpp
LIB_OBJ   := $(BUILD_DIR)/logger.o
APP_SRC := $(wildcard $(APP_DIR)/*.cpp)
APP_OBJ := $(patsubst $(APP_DIR)/%.cpp,$(BUILD_DIR)/%.o,$(APP_SRC))

# Tests
TEST_DIR := tests
LIB_TEST_SRC := $(TEST_DIR)/test_logger.cpp
LIB_TEST_BIN := $(BUILD_DIR)/test_logger
APP_TEST_SRC := $(TEST_DIR)/test_app.cpp
APP_TEST_BIN := $(BUILD_DIR)/test_app

.PHONY: all lib app clean run test help

all: lib app

# DL
lib: $(LIB_DIR)/$(LIB_NAME)

$(LIB_DIR)/$(LIB_NAME): $(LIB_OBJ) | $(LIB_DIR)
	$(CXX) $(LDFLAGS) -o $@ $<

$(LIB_OBJ): $(LIB_SRC) $(INC_DIR)/logger.h | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -I$(INC_DIR) -c $< -o $@

# App
app: $(BIN_DIR)/$(APP_NAME)

$(BIN_DIR)/$(APP_NAME): $(APP_OBJ) $(LIB_DIR)/$(LIB_NAME) | $(BIN_DIR)
	$(CXX) -o $@ $(APP_OBJ) -L$(LIB_DIR) -llogger -Wl,-rpath,'$$ORIGIN/../lib'

$(BUILD_DIR)/%.o: $(APP_DIR)/%.cpp $(INC_DIR)/logger.h | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -I$(INC_DIR) -c $< -o $@

# Create dir
$(BUILD_DIR) $(LIB_DIR) $(BIN_DIR):
	mkdir -p $@

# Run app (for example: make run LOGFILE=test.log LEVEL=info)
run: app
	$(BIN_DIR)/$(APP_NAME) $(LOGFILE) $(LEVEL)

# Tests
test: $(LIB_TEST_BIN) $(APP_TEST_BIN)
	./$(LIB_TEST_BIN)
	./$(APP_TEST_BIN)

$(LIB_TEST_BIN): $(LIB_TEST_SRC) $(LIB_DIR)/$(LIB_NAME) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -I$(INC_DIR) -I$(APP_DIR) $< -o $@ -L$(LIB_DIR) -llogger -Wl,-rpath,'$$ORIGIN/lib'

# App logic (levels.h, task_queue.h) is header-only and needs no liblink
$(APP_TEST_BIN): $(APP_TEST_SRC) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -I$(INC_DIR) -I$(APP_DIR) $< -o $@

clean:
	rm -rf $(BUILD_DIR)

help:
	@echo "Available targets:"
	@echo "  make        - build the library and the application"
	@echo "  make lib    - build only the library"
	@echo "  make app    - build only the application"
	@echo "  make test   - build and run the tests"
	@echo "  make run    - run the application"
	@echo "  make clean  - remove temporary files"

-include $(wildcard $(BUILD_DIR)/*.d)