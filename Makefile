CC ?= cc
CFLAGS ?= -std=c11 -D_DEFAULT_SOURCE -Wall -Wextra -Wpedantic -Werror
LDLIBS ?= -pthread
BUILD_DIR := build
TARGETS := \
	$(BUILD_DIR)/producer-consumer \
	$(BUILD_DIR)/reader-preference \
	$(BUILD_DIR)/writer-preference

.PHONY: all clean test

all: $(TARGETS)

$(BUILD_DIR)/producer-consumer: producer_consumer.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $< -o $@ $(LDLIBS)

$(BUILD_DIR)/reader-preference: reader_preference_rwlock.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $< -o $@ $(LDLIBS)

$(BUILD_DIR)/writer-preference: writer_preference_rwlock.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $< -o $@ $(LDLIBS)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

test: all
	bash tests/smoke_test.sh $(BUILD_DIR)

clean:
	rm -rf $(BUILD_DIR)