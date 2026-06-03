#include <string.h>

#define MAX_CLIENTS 100
#define MESSAGE_SIZE 2048
#define MESSAGE_QUEUE_KEY 1234

// Message types for the message queue.
#define READER_MESSAGE_TYPE 1
#define WRITER_MESSAGE_TYPE 2
#define DELETE_MESSAGE_TYPE 3

static inline void set_buffer(char *buffer, const char *content) {
    memset(buffer, 0, MESSAGE_SIZE);
    strncpy(buffer, content, MESSAGE_SIZE - 1);
}
