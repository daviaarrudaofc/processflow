CC = gcc
CFLAGS = -Wall -Wextra -g

all: processflow

processflow: processflow.c
	$(CC) $(CFLAGS) processflow.c -o processflow

clean:
	rm -f processflow

test: processflow
	printf "task um /bin/echo um\\ntask dois /bin/echo dois\\nrun sequential um dois\\nexit\\n" | ./processflow
