# Record Management System
#
#   make              build bin/rms
#   make test         build and run the unit tests
#   make MYSQL=1      build the MySQL store as well (needs Connector/C++)
#   make clean        delete everything that was built
#
# The same file works with GNU make on Linux and with mingw32-make on Windows.

CXX      ?= g++
CXXSTD   ?= c++17
WARNINGS  = -Wall -Wextra -Wpedantic -Wshadow -Wconversion
CXXFLAGS ?= -std=$(CXXSTD) $(WARNINGS) -O2 -Isrc
LDFLAGS  ?=

# --- the MySQL store is optional ---------------------------------------------
# Without MYSQL=1 the program is built with the file store alone and needs no
# library at all. With MYSQL=1 the connector headers must be reachable; point
# MYSQL_INC and MYSQL_LIB at them if they are not in the default place.
MYSQL_INC ?=
MYSQL_LIB ?=
ifdef MYSQL
CXXFLAGS += -DRMS_WITH_MYSQL $(if $(MYSQL_INC),-I$(MYSQL_INC),)
LDFLAGS  += $(if $(MYSQL_LIB),-L$(MYSQL_LIB),) -lmysqlcppconn
endif

# --- the two kinds of machine this is built on -------------------------------
ifeq ($(OS),Windows_NT)
    EXE := .exe
    # MinGW builds otherwise look for libstdc++-6.dll and two more beside them,
    # and the program will not start on a machine without the compiler. Built
    # in, the .exe in bin/ runs anywhere on its own. The MySQL build is left
    # dynamic, because the connector comes as a DLL in any case.
    ifndef MYSQL
        LDFLAGS += -static
    endif
else
    EXE :=
endif

# --- which shell the recipes will actually be run with -----------------------
# On Windows that is cmd.exe, unless an sh.exe is somewhere on the PATH, and
# then make uses that instead. It is on the PATH whenever make is started from
# Git Bash or MSYS2, which is often. The two need different commands to make
# and to remove a folder, so this asks rather than guessing from the operating
# system: a POSIX shell turns $$ into its process id, cmd.exe leaves it alone.
# ($(SHELL) is no help here; on Windows it reads "sh.exe" either way.)
# Both sides are written $$$$ so that make hands a literal $$ to each of them.
ifeq ($(shell echo $$$$),$$$$)
    mkdir   = @if not exist "$(subst /,\,$1)" mkdir "$(subst /,\,$1)"
    rmdir_p = @if exist "$(subst /,\,$1)" rmdir /s /q "$(subst /,\,$1)"
else
    mkdir   = @mkdir -p $1
    rmdir_p = @rm -rf $1
endif

BUILD_DIR := build
BIN_DIR   := bin
SRC_DIRS  := src/domain src/storage src/service src/export src/cli

SOURCES   := $(foreach dir,$(SRC_DIRS),$(wildcard $(dir)/*.cpp))
OBJECTS   := $(patsubst %.cpp,$(BUILD_DIR)/%.o,$(SOURCES))
MAIN_OBJ  := $(BUILD_DIR)/main.o

TEST_SRC  := $(wildcard tests/*.cpp)
TEST_OBJ  := $(patsubst %.cpp,$(BUILD_DIR)/%.o,$(TEST_SRC))

TARGET       := $(BIN_DIR)/rms$(EXE)
TEST_TARGET  := $(BIN_DIR)/rms_tests$(EXE)

.PHONY: all test clean run help

all: $(TARGET)

$(TARGET): $(OBJECTS) $(MAIN_OBJ)
	$(call mkdir,$(BIN_DIR))
	$(CXX) $(OBJECTS) $(MAIN_OBJ) -o $@ $(LDFLAGS)
	@echo Built $@

$(TEST_TARGET): $(OBJECTS) $(TEST_OBJ)
	$(call mkdir,$(BIN_DIR))
	$(CXX) $(OBJECTS) $(TEST_OBJ) -o $@ $(LDFLAGS)

# One rule for every .cpp, wherever it lives. -MMD writes the header
# dependencies next to the object file, so touching a header rebuilds what
# needs rebuilding.
$(BUILD_DIR)/%.o: %.cpp
	$(call mkdir,$(dir $@))
	$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

test: $(TEST_TARGET)
	./$(TEST_TARGET)

run: $(TARGET)
	./$(TARGET)

clean:
	$(call rmdir_p,$(BUILD_DIR))
	$(call rmdir_p,$(BIN_DIR))
	@echo Cleaned

help:
	@echo make          build bin/rms
	@echo make test     build and run the unit tests
	@echo make run      build and start the program
	@echo make MYSQL=1  build the MySQL store as well
	@echo make clean    delete everything that was built

-include $(OBJECTS:.o=.d) $(MAIN_OBJ:.o=.d) $(TEST_OBJ:.o=.d)
