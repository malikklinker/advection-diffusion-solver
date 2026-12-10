CC = gcc
CFLAGS = -Wall -Wextra -Wpedantic -o3
TARGET = advect_diff.ex
OBJ = advect_diff.o computeError.o finiteDifference.o output.o problemSetup.o read_initFile.o
LDFLAGS = -lm
DEPS = *.h

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

%.o: %.c $(DEPS)
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(TARGET) $(OBJ)
