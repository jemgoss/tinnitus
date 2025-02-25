SRC_DIR := src
BUILD_DIR := build

%: $(SRC_DIR)/%.c $(BUILD_DIR)
	gcc -o $(BUILD_DIR)/$@ $(SRC_DIR)/$@.c -lm /usr/lib/libjack.so -D__PROJECT_VERSION__="1.0"

# test: $(SRC_DIR)/test.cpp $(BUILD_DIR)
# 	c++ -o $(BUILD_DIR)/test $(SRC_DIR)/test.cpp

# $(BUILD_DIR)/splitwav.o: $(SRC_DIR)/splitwav.cpp $(BUILD_DIR)
# 	c++ -o $(BUILD_DIR)/splitwav.o -c $(SRC_DIR)/splitwav.cpp \
# 		-DSPLEETER_MODELS=\"/usr/lib/spleeter/models\" \
# 		-I../spleeterpp/src \
# 		-I../spleeterpp/build/_deps/wave-src/src \
# 		-I../spleeterpp/build/_deps/eigen3-src

# splitwav: $(BUILD_DIR)/splitwav.o $(BUILD_DIR)
# 	c++ -o $(BUILD_DIR)/splitwav $(BUILD_DIR)/splitwav.o \
# 		-Wl,-rpath,/home/jem/spleeterpp/build/tensorflow/lib \
# 		-L../spleeterpp/build/src/spleeter \
# 		-L../spleeterpp/build/src/spleeter_common \
# 		-L../spleeterpp/build/_deps/wave-build/src/wave \
# 		-L../spleeterpp/build/tensorflow/lib \
# 		-lspleeter \
# 		-lwave \
# 		-lspleeter_common \
# 		-ltensorflow \
# 		-ltensorflow_framework

## Location in which to place build artifacts.
BUILD_DIR ?= $(shell pwd)/build
$(BUILD_DIR):
	@mkdir -p $(BUILD_DIR)
