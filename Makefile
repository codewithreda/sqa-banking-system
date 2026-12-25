CC = gcc
PYTHON ?= python3
CFLAGS ?= -std=c11 -Wall -Wextra -pedantic -g
SOURCES = $(addprefix src/, main.c session.c account.c transaction.c validation.c file_io.c errors.c)

bank: $(SOURCES) $(wildcard src/*.h)
	$(CC) $(CFLAGS) -Isrc -o bank $(SOURCES)

smoke: bank
	$(PYTHON) tests/smoke.py

test:
	$(PYTHON) tests/run_tests.py

coverage:
	$(PYTHON) tests/run_tests.py --coverage

mutants:
	$(PYTHON) mutants/run_mutants.py

records:
	$(PYTHON) docs/make_records.py

regression-demo:
	$(PYTHON) regression/run_demo.py

evidence:
	$(PYTHON) tests/collect_evidence.py

clean:
	$(PYTHON) -c "import glob,os,shutil; shutil.rmtree('build', True); [os.remove(f) for f in glob.glob('bank')+glob.glob('bank.exe')+glob.glob('*.gc*')]"

.PHONY: smoke test coverage mutants records regression-demo evidence clean
