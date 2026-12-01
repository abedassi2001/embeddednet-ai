FROM gcc:14-bookworm

WORKDIR /app

COPY main/protocol.c main/protocol.h ./main/
COPY tests/ ./tests/

RUN gcc -std=c11 -Wall -Wextra -Werror \
    -Imain main/protocol.c tests/protocol_test.c \
    -o /app/protocol_test

RUN gcc -std=c11 -Wall -Wextra -Werror \
    -Imain main/protocol.c tests/buffer_test.c \
    -o /app/buffer_test

CMD ["/bin/sh", "-c", "/app/protocol_test && /app/buffer_test"]