CC = gcc
CFLAGS = -Wall -Wextra -g

all: processflow

processflow: processflow.c
	$(CC) $(CFLAGS) processflow.c -o processflow

clean:
	rm -f processflow

test: processflow
	printf "workdir /tmp\\ntask pasta /bin/pwd\\nrun pasta\\nexit\\n" | ./processflow
