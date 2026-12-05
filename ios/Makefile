# Theos makefile - Pixel Quest for the iPad (iOS 9+, armv7, jailbreak/AppSync). CI copies ../src to ./src first.
# iphone:clang:<SDK>:<minimum iOS>. SDK 14.5 still has armv7; minimum iOS 9.0 (iPad 2).
TARGET := iphone:clang:14.5:9.0
ARCHS := armv7
BUILD_NO ?= 0

include $(THEOS)/makefiles/common.mk

APPLICATION_NAME = PixelQuest

PixelQuest_FILES = src/main.c src/net_sock.c src/ios/sdl_ios.m
PixelQuest_FRAMEWORKS = UIKit Foundation CoreGraphics QuartzCore AudioToolbox AVFoundation GameController
PixelQuest_CFLAGS = -fobjc-arc -O2 -DPQ_IOS -DPQ_BUILD=$(BUILD_NO) -Isrc/shim -Isrc -Wno-error \
	-Wno-unused-function -Wno-unused-variable -Wno-deprecated-declarations \
	-Werror=unguarded-availability -Werror=unguarded-availability-new -Werror=implicit-function-declaration \
	-Werror=return-type
PixelQuest_CODESIGN_FLAGS = -S

include $(THEOS_MAKE_PATH)/application.mk
