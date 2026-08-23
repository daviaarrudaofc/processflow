CC = gcc
CFLAGS = -Wall -Wextra -g

all: processflow

processflow: processflow.c
	$(CC) $(CFLAGS) processflow.c -o processflow

clean:
	rm -f processflow

test: processflow
	printf "task listar /bin/echo banana abacaxi\\ntask trocar /usr/bin/tr a-z A-Z\\ntask contar /usr/bin/wc -w\\noutput contar saida.txt\\nrun pipe listar trocar contar\\nexit\\n" | ./processflow
