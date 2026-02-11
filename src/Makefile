CC = gcc
CFLAGS = -std=c11 -Wall -Werror -Wextra
GCOV_FLAGS = -fprofile-arcs -ftest-coverage
CHECK_FLAGS = $(shell pkg-config --cflags --libs check 2>/dev/null || echo "-lcheck -lm -lsubunit -lpthread")

SRC = s21_string.c s21_strerror.c s21_sprintf.c s21_sscanf.c s21_csharp.c
OBJ = $(SRC:.c=.o)
LIBRARY = s21_string.a

all: $(LIBRARY)

$(LIBRARY): $(OBJ)
	ar rcs $(LIBRARY) $(OBJ)
	ranlib $(LIBRARY)

%.o: %.c s21_string.h
	$(CC) $(CFLAGS) -c $< -o $@

test: $(LIBRARY)
	$(CC) $(CFLAGS) s21_tests.c -L. -l:$(LIBRARY) $(CHECK_FLAGS) -lm -o s21_test
	./s21_test

gcov_report:
	$(CC) $(CFLAGS) $(GCOV_FLAGS) $(SRC) s21_tests.c $(CHECK_FLAGS) -lm -o s21_test_gcov
	./s21_test_gcov
	lcov --capture --directory . --output-file coverage.info --no-external
	genhtml coverage.info --output-directory report
	@echo "Report generated in report/ directory"

clean:
	rm -f *.o *.a *.gcno *.gcda *.gcov coverage.info s21_test s21_test_gcov
	rm -rf report

rebuild: clean all

.PHONY: all test gcov_report clean rebuild
