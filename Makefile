CC = gcc
PYTHON ?= python3
CFLAGS ?= -std=c11 -Wall -Wextra -pedantic -g
SOURCES = main.c session.c account.c transaction.c validation.c file_io.c errors.c

bank: $(SOURCES) $(wildcard *.h)
	$(CC) $(CFLAGS) -o bank $(SOURCES)

smoke: bank
	$(PYTHON) tests/smoke.py

clean:
	$(PYTHON) -c "import glob,os; [os.remove(f) for f in glob.glob('bank')+glob.glob('bank.exe')+glob.glob('*.gc*')]"

.PHONY: smoke clean
