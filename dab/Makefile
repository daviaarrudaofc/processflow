CC = gcc
CFLAGS = -Wall -Wextra -g

all: processflow

processflow: processflow.c
	$(CC) $(CFLAGS) processflow.c -o processflow

clean:
	rm -f processflow

test: processflow
	printf "task espera /bin/sleep 1\\nstart espera\\njobs\\nwait 1\\njobs\\nexit\\n" | ./processflow
