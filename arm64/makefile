CC = clang++

LDFLAGS = -I/opt/homebrew/include -L/opt/homebrew/lib -lraylib \
          -framework OpenGL -framework Cocoa -framework IOKit

SOURCE = mandelbrot_5_fps.cpp
TARGET = out


all: help

no-opt: mandelbrot_no_opt.cpp
	@echo "-----------------------------------------------------------------------------------------"
	$(CC) -o $(TARGET) mandelbrot_no_opt.cpp $(LDFLAGS)
	@echo "-----------------------------------------------------------------------------------------"

run-no-opt: no-opt
	./$(TARGET)

O3-opt: mandelbrot_no_opt.cpp
	@echo "-----------------------------------------------------------------------------------------"
	$(CC) -O3 -o $(TARGET) mandelbrot_no_opt.cpp $(LDFLAGS)
	@echo "-----------------------------------------------------------------------------------------"

run-O3-opt: O3-opt
	./$(TARGET)

buf-opt: mandelbrot_buffering.cpp
	@echo "-----------------------------------------------------------------------------------------"
	$(CC) -O3 -o $(TARGET) mandelbrot_buffering.cpp $(LDFLAGS)
	@echo "-----------------------------------------------------------------------------------------"

run-buf-opt: buf-opt
	./$(TARGET)

neon-opt: mandelbrot_neon.cpp
	@echo "-----------------------------------------------------------------------------------------"
	$(CC) -O3 -arch arm64 -ffast-math -mcpu=apple-m4 -mtune=apple-m4 -funroll-loops -flto -o $(TARGET) mandelbrot_neon.cpp -lraylib -lm $(LDFLAGS)
	@echo "-----------------------------------------------------------------------------------------"

run-neon-opt: neon-opt
	./$(TARGET)

dneon-opt: mandelbrot_dneon.cpp
	@echo "-----------------------------------------------------------------------------------------"
	$(CC) -O3 -arch arm64 -ffast-math -mcpu=apple-m4 -mtune=apple-m4 -funroll-loops -flto -o $(TARGET) mandelbrot_dneon.cpp -lraylib -lm $(LDFLAGS)
	@echo "-----------------------------------------------------------------------------------------"

run-dneon-opt: dneon-opt
	./$(TARGET)

qneon-opt: mandelbrot_qneon.cpp
	@echo "-----------------------------------------------------------------------------------------"
	$(CC) -O3 -arch arm64 -ffast-math -mcpu=apple-m4 -mtune=apple-m4 -funroll-loops -flto -o $(TARGET) mandelbrot_qneon.cpp -lraylib -lm $(LDFLAGS)
	@echo "-----------------------------------------------------------------------------------------"

run-qneon-opt: qneon-opt
	./$(TARGET)

sme-opt: mandelbrot_sme.cpp
	@echo "-----------------------------------------------------------------------------------------"
	$(CC) -O3 -march=armv9-a+sme -DARM_SME -o $(TARGET) mandelbrot_sme.cpp $(LDFLAGS)
	@echo "-----------------------------------------------------------------------------------------"

run-sme-opt: sme-opt
	./$(TARGET)

run: run-O3-opt

clean:
	rm -f $(TARGET)

.PHONY: no-opt run-no-opt O3-opt run-O3-opt buf-opt run-buf-opt neon-opt run-neon-opt dneon-opt run-dneon-opt qneon-opt run-qneon-opt sme-opt run-sme-opt run clean