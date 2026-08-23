CC = gcc
CFLAGS = -Wall -Wextra -g

all: processflow

processflow: processflow.c
	$(CC) $(CFLAGS) processflow.c -o processflow

clean:
	rm -f processflow

test: processflow
	printf "task teste /bin/echo resultado\\noutput teste saida.txt\\nrun teste\\nexit\\n" | ./processflow
