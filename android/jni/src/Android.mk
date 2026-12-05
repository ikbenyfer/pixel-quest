# The game: one unity build (main.c includes the rest) + the socket code
LOCAL_PATH := $(call my-dir)
include $(CLEAR_VARS)
LOCAL_MODULE := main
LOCAL_C_INCLUDES := $(LOCAL_PATH)/../SDL/include
LOCAL_SRC_FILES := main.c net_sock.c
LOCAL_CFLAGS := -std=gnu11 -O2 -DNDEBUG -DPQ_BUILD=$(PQ_BUILD) -Wall -Wno-unused-parameter -Wno-unused-function -Wno-unused-variable -Wno-misleading-indentation
LOCAL_SHARED_LIBRARIES := SDL2
LOCAL_LDLIBS := -llog -landroid -lm
include $(BUILD_SHARED_LIBRARY)
