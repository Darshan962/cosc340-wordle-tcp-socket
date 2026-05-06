/*
 * COSC340 Wordle TCP Assignment
 * Author: Darshan Baniya
 *
 * Generative AI Usage:
 * I used ChatGPT to help with debugging, understanding socket structure,
 * and improving comments/readability.
 *
 * I confirm that I understand the code and tested it myself.
 */
 
#include <ctype.h>
#include <netdb.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#define MAX_WORDS 20000
#define WORD_LEN 5
#define LINE_LEN 256

static char guessWords[MAX_WORDS][WORD_LEN + 1];
static int guessCount = 0;

static void error_exit(const char *msg) {
    perror(msg);
    exit(1);
}

static void trim_newline(char *s) {
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == '\n' || s[len - 1] == '\r')) {
        s[len - 1] = '\0';
        len--;
    }
}

static void to_upper_word(const char *src, char *dst) {
    for (int i = 0; i < WORD_LEN; i++) {
        dst[i] = (char)toupper((unsigned char)src[i]);
    }
    dst[WORD_LEN] = '\0';
}

static int is_five_letters(const char *s) {
    if ((int)strlen(s) != WORD_LEN) {
        return 0;
    }
    for (int i = 0; i < WORD_LEN; i++) {
        if (!isalpha((unsigned char)s[i])) {
            return 0;
        }
    }
    return 1;
}

/* Load all valid 5-letter words from guess.txt */
static void load_words(const char *filename) {
    FILE *fp = fopen(filename, "r");
    char line[LINE_LEN];

    if (fp == NULL) {
        fprintf(stderr, "ERROR opening %s\n", filename);
        exit(1);
    }

    guessCount = 0;
    while (fgets(line, sizeof(line), fp) != NULL) {
        trim_newline(line);
        if (is_five_letters(line)) {
            if (guessCount >= MAX_WORDS) {
                fprintf(stderr, "ERROR too many words in %s\n", filename);
                fclose(fp);
                exit(1);
            }
            to_upper_word(line, guessWords[guessCount]);
            guessCount++;
        }
    }
    fclose(fp);
}

/* Check if a word exists in the guess word list */
static int word_in_list(const char *word) {
    char upper[WORD_LEN + 1];
    to_upper_word(word, upper);
    for (int i = 0; i < guessCount; i++) {
        if (strcmp(upper, guessWords[i]) == 0) {
            return 1;
        }
    }
    return 0;
}

/* Read one line from the socket */
static int read_line(int fd, char *buffer, int size) {
    int i = 0;
    char c;
    int n;

    while (i < size - 1) {
        n = (int)read(fd, &c, 1);
        if (n < 0) {
            return -1;
        }
        if (n == 0) {
            if (i == 0) return 0;
            break;
        }
        if (c == '\n') {
            break;
        }
        if (c != '\r') {
            buffer[i++] = c;
        }
    }
    buffer[i] = '\0';
    return i;
}

/* Send a message to the server */
static int send_line(int fd, const char *message) {
    char line[LINE_LEN];
    int length;

    snprintf(line, sizeof(line), "%s\n", message);
    length = (int)strlen(line);
    return (int)write(fd, line, length);
}

/* Validate server response according to protocol */
static int valid_hint_or_score(const char *s) {
    if (strcmp(s, "GAME OVER") == 0) return 1;
    if (strcmp(s, "INVALID GUESS") == 0) return 1;
    if (strcmp(s, "INVALID WORD") == 0) return 1;

    if ((int)strlen(s) == WORD_LEN) {
        for (int i = 0; i < WORD_LEN; i++) {
            if (!(s[i] == '_' || isalpha((unsigned char)s[i]))) {
                return 0;
            }
        }
        return 1;
    }

    for (int i = 0; s[i] != '\0'; i++) {
        if (!isdigit((unsigned char)s[i])) {
            return 0;
        }
    }
    return strlen(s) > 0;
}

/* Client requires host and port */
int main(int argc, char *argv[]) {
    int sockfd, portno;
    struct sockaddr_in serv_addr;
    struct hostent *server;
    char buffer[LINE_LEN];
    char guess[LINE_LEN];

    if (argc < 3) {
        fprintf(stderr, "Usage: %s host port\n", argv[0]);
        exit(1);
    }

    load_words("guess.txt");

    portno = atoi(argv[2]);
    /* Create TCP socket*/
    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) error_exit("ERROR opening socket");

    server = gethostbyname(argv[1]);
    if (server == NULL) {
        fprintf(stderr, "ERROR, no such host\n");
        exit(1);
    }

    bzero((char *)&serv_addr, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    bcopy((char *)server->h_addr, (char *)&serv_addr.sin_addr.s_addr, server->h_length);
    serv_addr.sin_port = htons(portno);

    if (connect(sockfd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        error_exit("ERROR connecting");
    }

    /* Automatically start the game as required */
    if (send_line(sockfd, "START GAME") < 0) {
        error_exit("ERROR writing to socket");
    }

    if (read_line(sockfd, buffer, sizeof(buffer)) <= 0) {
        fprintf(stderr, "Server closed the connection unexpectedly.\n");
        close(sockfd);
        exit(1);
    }

    /* Expect initial hint from server */
    if (strcmp(buffer, "_____") != 0) {
        fprintf(stderr, "Server sent an invalid start response.\n");
        close(sockfd);
        exit(1);
    }

    printf("Game started. Hint: %s\n", buffer);

    /* Keep asking for guesses until the game ends */
    while (1) {
        printf("Enter a five-letter guess: ");
        if (fgets(guess, sizeof(guess), stdin) == NULL) {
            printf("Input closed.\n");
            break;
        }
        trim_newline(guess);

        /* Do not send invalid guesses to server */
        if (!is_five_letters(guess)) {
            printf("Please enter exactly five letters.\n");
            continue;
        }
        if (!word_in_list(guess)) {
            printf("That word is not in the guess word list.\n");
            continue;
        }

        if (send_line(sockfd, guess) < 0) {
            error_exit("ERROR writing to socket");
        }

        if (read_line(sockfd, buffer, sizeof(buffer)) <= 0) {
            fprintf(stderr, "Server closed the connection unexpectedly.\n");
            break;
        }

        if (!valid_hint_or_score(buffer)) {
            fprintf(stderr, "Server sent an invalid message.\n");
            break;
        }

        if (strcmp(buffer, "INVALID GUESS") == 0 || strcmp(buffer, "INVALID WORD") == 0) {
            fprintf(stderr, "Server rejected a guess that the client believed was valid.\n");
            break;
        }

        /* A number from the server means final score */
        if (isdigit((unsigned char)buffer[0])) {
            printf("Score: %s valid guesses\n", buffer);
            if (read_line(sockfd, buffer, sizeof(buffer)) <= 0 || strcmp(buffer, "GAME OVER") != 0) {
                fprintf(stderr, "Server did not finish with GAME OVER.\n");
                break;
            }
            printf("GAME OVER\n");
            break;
        }

        printf("Hint: %s\n", buffer);
    }

    close(sockfd);
    return 0;
}

