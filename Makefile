CC := gcc
PKGS := libmicrohttpd libcjson libcurl
CFLAGS := -std=c11 -Wall -Wextra -Wpedantic -pthread \
					-D_POSIX_C_SOURCE=200809 $(shell pkg-config --cflags $(PKGS))
LDFLAGS :=  -pthread
LDLIBS := $(shell pkg-config --libs $(PKGS))

ifeq ($(OS),Windows_NT)
TARGET := main.exe
RUN_TARGET := ./main.exe
LDLIBS += -lws2_32
else
TARGET := main
RUN_TARGET := ./main
endif
SRCS := main.c Api/http_response.c Api/handlers/handlers.c \
		Api/routers/router.c Api/services/services.c utils/utils.c
OBJS := $(SRCS:.c=.o)
DEPS := $(OBJS:.o=.d)

.PHONY: all ui-build run clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(LDFLAGS) $^ $(LDLIBS) -o $@

%.o: %.c 
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

run: $(TARGET)
	$(MAKE) ui-build
	$(RUN_TARGET)

ui-build:
	cd Ui/server-guide-ui && npm run build

clean:
	$(RM) main main.exe $(OBJS) $(DEPS)

-include $(DEPS)
