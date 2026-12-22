CC = gcc
FLAGS = -Wall -g -o
TARGET = test
OBJS = test.o helper.o

default: $(TARGET)

helper.c: helper.h

test.c: helper.h

helper.o: helper.c helper.h
	$(CC) $(FLAGS) -c -o $@ $<

test.o: test.c helper.h
	$(CC) $(FLAGS) -c -o $@ $<


$(TARGET): $(OBJS)
	$(CC) $(FLAGS) -o $(TARGET) $(OBJS) helper.h

.PHONY: clean

clean:
	rm *.o


