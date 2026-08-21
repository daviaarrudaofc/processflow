CC = gcc
CFLAGS = -Wall -Wextra -g

all: processflow

processflow: processflow.c
	$(CC) $(CFLAGS) processflow.c -o processflow

clean:
	rm -f processflow

test: processflow
	printf "task listar /bin/echo oi\\nrun listar\\nexit\\n" | ./processflow
