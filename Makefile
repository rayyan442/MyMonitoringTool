CC = gcc
CFLAGS = -Wall -g -std=c99 -Werror

myMonitoringTool: main.o stats.o display.o parse.o
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.c stats.h display.h parse.h
	$(CC) $(CFLAGS) -c $< -o $@

.PHONY: clean
clean:
	rm -f *.o myMonitoringTool

.PHONY: help
help:
	@echo "Targets:"
	@echo "myMonitoringTool : Build the program"
	@echo "clean           : Remove compiled files"
	@echo "help            : Show this help message"