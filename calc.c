
#include <string.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

typedef enum {
	TOKEN_OPERAND,
	TOKEN_OPERATOR,
	TOKEN_FLAG
} token_type_t;

typedef struct {
	union {
		char operator;
		double operand;
	} value;
	token_type_t type;
} token_t;

void token_init(token_t *token) {
	token->type = 0;
	token->value.operand = 0;
}

typedef struct {
	token_t *tokens;
	size_t tokens_count, tokens_len;
} token_stream_t;

void token_stream_append(token_stream_t *stream, token_t token) {
	stream->tokens[stream->tokens_count++] = token;
	if(stream->tokens_count == stream->tokens_len) {
		token_t *next = (token_t*)malloc((sizeof(token_t) * stream->tokens_len) * 2);
		memcpy(next, stream->tokens, stream->tokens_len * sizeof(token_t));
		free(stream->tokens);
		stream->tokens = next;
	}
}

int token_stream_peek(token_stream_t *stream, token_t *dst) {
	if(!stream)
		return 0;
	if(stream->tokens_count > 0) {
		if(dst) {
			*dst = stream->tokens[stream->tokens_count - 1];
		}
		return 1;
	}
	else {
		return 0;
	}
}


int token_stream_pop(token_stream_t *stream, token_t *dst) {
	int stat = token_stream_peek(stream, dst);
	if(!stat) {
		return stat;
	}
	stream->tokens_count -= 1;
	return 1;
}

int prec(char value) {
	switch(value) {
		case '+':
		case '-':
			return 1;
		case '*':
		case '/':
			return 2;
		case '^':
			return 3;
		default: return 0;
	}
}

void token_stream_init(token_stream_t *stream) {
	stream->tokens_len = 32;
	stream->tokens_count = 0;
	stream->tokens = (token_t*)malloc(sizeof(token_t) * stream->tokens_len);
}

void token_stream_deinit(token_stream_t *stream) {
	stream->tokens_len = 0;
	stream->tokens_count = 0;
	free(stream->tokens);
}

void tokenize(token_stream_t *postfix_stream, char *infix_equation) {
	token_stream_t operators_stream;
	token_stream_init(&operators_stream);
	size_t n = 0;
	short building_operand_token = 0;
	token_t operand_token;
	while(infix_equation[n]) {
		char byte = infix_equation[n];
		int operator_precedence = 0;
		if('0' <= byte && byte <= '9') {
			if(!building_operand_token) {
				token_init(&operand_token);
				building_operand_token = 1;
			}
			operand_token.value.operand *= 10;
			operand_token.value.operand += byte - 0x30;
		}
		else if((operator_precedence = prec(byte))) {
			building_operand_token = 0;
			token_stream_append(postfix_stream, operand_token);
			token_t peek;
			while(1) {
				int contains_elements = token_stream_peek(&operators_stream, &peek);
				if(!contains_elements) {
					break;
				}
				int peek_prec = prec(peek.value.operator);
				if(peek_prec > operator_precedence) {
					token_stream_pop(&operators_stream, 0);
					token_stream_append(postfix_stream, peek);
				}
				else {
					break;
				}
			}
			token_t token = {
				.type = TOKEN_OPERATOR,
				.value.operator = byte
			};
			token_stream_append(&operators_stream, token);
		}
		else if (byte == '(') {
			token_t token = {
				.type = TOKEN_OPERATOR,
				.value.operator = byte
			};
			token_stream_append(&operators_stream, token);
		}
		else if(byte == ')') {
			token_t pop;
			while(token_stream_pop(&operators_stream, &pop)) {
				if(pop.type == TOKEN_FLAG) {
					break;
				}
				else {
					token_stream_append(postfix_stream, pop);
				}
			}
		}
		n++;
	}
	if(building_operand_token) {
		token_stream_append(postfix_stream, operand_token);
	}
	token_t peek_operator;
	while(token_stream_pop(&operators_stream, &peek_operator)) {
		token_stream_append(postfix_stream, peek_operator);
	}
	token_stream_deinit(&operators_stream);
}

int evaluate(token_stream_t *postfix, double *dst) {
	#define DEFER(c, x) fprintf(stderr, "%s\n", x); code = c; goto defer;
	int code = 0;
	token_stream_t cache;
	token_stream_init(&cache);
	for(size_t i = 0; i < postfix->tokens_count; i++) {
		token_t token = postfix->tokens[i];
		switch(token.type) {
			case TOKEN_FLAG: DEFER(5, "UNPOPPED FLAG");
			case TOKEN_OPERAND:
				token_stream_append(&cache, token);
				break;
			case TOKEN_OPERATOR: {
				token_t rhs_token;
				token_t lhs_token;
				if(!token_stream_pop(&cache, &rhs_token)) {
					DEFER(2, "Failed to get rhs token");
				}
				if(!token_stream_pop(&cache, &lhs_token)) {
					DEFER(2, "Failed to get lhs token");
				}
				double rhs = rhs_token.value.operand, lhs = lhs_token.value.operand;
				double output = 0;
				switch(token.value.operator) {
					case '+':
						output = lhs + rhs;
						break;
					case '-':
						output = lhs - rhs;
						break;
					case '*':
						output = lhs * rhs;
						break;
					case '/':
						output = lhs / rhs;
						break;
					default:
						DEFER(1, "UNKNOWN OPERATOR");
						goto defer;
				}
				token_t result = {
					.type = TOKEN_OPERAND,
					.value.operand = output
				};
				token_stream_append(&cache, result);
			}
				break;
		}
	}
	token_t peek;
	if(!token_stream_pop(&cache, &peek)) {
		DEFER(3, "FAILED TO GET OUTPUT OPERAND");
	}
	else {
		*dst = peek.value.operand;
	}
defer:
	#undef DEFER
	token_stream_deinit(&cache);
	return code;
}

void handle_args(int argc, char **argv, token_stream_t *stream) {
	for(int i = 1; i < argc; i++) {
		char *arg = argv[i];
		token_stream_init(stream);
		tokenize(stream, arg);
		double last_output;
		int stat = evaluate(stream, &last_output);
		if(stat == 0) {
			printf("%f\n", last_output);
		}
		token_stream_deinit(stream);
	}
}

int main(int argc, char **argv) {
	token_stream_t stream;
	handle_args(argc, argv, &stream);
	char buffer[256];
	while(1) {
		printf("please enter equation: ");
		if(fflush(stdout) == EOF) {
			perror("FAILED TO FLUSH OUTPUT STREAMS");
			return 1;
		}
		size_t read_equation_len = 1 << 4, read_equation_count = 0;
		char *read_equation = (char*)malloc(read_equation_len);
		while(fgets(buffer, sizeof(buffer), stdin) != 0) {
			size_t n = 0;
			int want_process = 0;
			while(1) {
				if(buffer[n] == 0 || buffer[n] == EOF || buffer[n] == '\n') {
					want_process = 1;
					break;
				}
				read_equation[read_equation_count++] = buffer[n];
				if(read_equation_len == read_equation_count) {
					read_equation_len *= 2;
					char *replace = (char*)malloc(read_equation_len);
					for(size_t i = 0; i < read_equation_len; i++) {
						replace[i] = i < read_equation_len / 2 ? read_equation[i] : 0;
					}
					free(read_equation);
					read_equation = replace;
				}
				n++;
			}
			if(want_process) break;
		}
		printf("processing\n");
		token_stream_init(&stream);
		tokenize(&stream, read_equation);
		double output;
		if(evaluate(&stream, &output) == 0) {
			printf("output: %f\n", output);
		}
		else {
			fprintf(stderr, "Failed to get output\n");
		}
		token_stream_deinit(&stream);
		free(read_equation);
	}
}
