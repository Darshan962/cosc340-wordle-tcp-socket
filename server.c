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
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

#define MAX_WORDS 20000
#define WORD_LEN 5
#define LINE_LEN 256

/* store target and guess words loaded from files */
static char targetWords[MAX_WORDS][WORD_LEN + 1];
static char guessWords[MAX_WORDS][WORD_LEN + 1];
static int targetCount = 0;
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

/* Load valid 5-letter words from a word list file */
static void load_words(const char *filename, char words[][WORD_LEN + 1], int *count) {
    FILE *fp = fopen(filename, "r");
    char line[LINE_LEN];

    if (fp == NULL) {
        fprintf(stderr, "ERROR opening %s\n", filename);
        exit(1);
    }

    *count = 0;
    while (fgets(line, sizeof(line), fp) != NULL) {
        trim_newline(line);
        if (is_five_letters(line)) {
            if (*count >= MAX_WORDS) {
                fprintf(stderr, "ERROR too many words in %s\n", filename);
                fclose(fp);
                exit(1);
            }
            to_upper_word(line, words[*count]);
            (*count)++;
        }
    }
    fclose(fp);

    if (*count == 0) {
        fprintf(stderr, "ERROR no usable words in %s\n", filename);
        exit(1);
    }
}

/* check if a guess exists in the valid guess word list */
static int word_in_list(const char *word, char words[][WORD_LEN + 1], int count) {
    char upper[WORD_LEN + 1];
    to_upper_word(word, upper);
    for (int i = 0; i < count; i++) {
        if (strcmp(upper, words[i]) == 0) {
            return 1;
        }
    }
    return 0;
}

/* read one line from the connected client */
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

/* send one protocol message to the client */
static int send_line(int fd, const char *message) {
    char line[LINE_LEN];
    int length;

    snprintf(line, sizeof(line), "%s\n", message);
    length = (int)strlen(line);
    return (int)write(fd, line, length);
}

/* Build the Wordle-style hint using the assignment priority rules */
static void make_hint(const char *guess, const char *target, char *hint) {
    char upperGuess[WORD_LEN + 1];
    int matched[WORD_LEN] = {0, 0, 0, 0, 0};

    to_upper_word(guess, upperGuess);

    for (int i = 0; i < WORD_LEN; i++) {
        hint[i] = '_';
    }
    hint[WORD_LEN] = '\0';

    /* correct letter in the correct position. */
    for (int i = 0; i < WORD_LEN; i++) {
        if (upperGuess[i] == target[i]) {
            hint[i] = upperGuess[i];
            matched[i] = 1;
        }
    }

    /* letter occurs elsewhere and has not already been matched. */
    for (int i = 0; i < WORD_LEN; i++) {
        if (hint[i] == '_') {
            for (int j = 0; j < WORD_LEN; j++) {
                if (!matched[j] && upperGuess[i] == target[j]) {
                    hint[i] = (char)tolower((unsigned char)upperGuess[i]);
                    matched[j] = 1;
                    break;
                }
            }
        }
    }
}

/* Handle one complete game for one connected client */
static void play_game(int clientfd) {
    char buffer[LINE_LEN];
    char target[WORD_LEN + 1];
    char upperGuess[WORD_LEN + 1];
    char hint[WORD_LEN + 1];
    int validGuesses = 0;

    if (read_line(clientfd, buffer, sizeof(buffer)) <= 0) {
        return;
    }

    /* client must begin with START GAME */
    if (strcmp(buffer, "START GAME") != 0) {
        return;
    }

    /* choose a random target word and send the initial hint */
    strcpy(target, targetWords[rand() % targetCount]);
    send_line(clientfd, "_____");

    while (1) {
        int n = read_line(clientfd, buffer, sizeof(buffer));
        if (n <= 0) {
            return;
        }

        /* Invalid guess format not exactly five letters */
        if (!is_five_letters(buffer)) {
            send_line(clientfd, "INVALID GUESS");
            continue;
        }

        /* valid format but not in guess.txt */
        if (!word_in_list(buffer, guessWords, guessCount)) {
            send_line(clientfd, "INVALID WORD");
            return;
        }

        validGuesses++;
        to_upper_word(buffer, upperGuess);

        /* correct guess send score then GAME OVER */
        if (strcmp(upperGuess, target) == 0) {
            char score[LINE_LEN];
            snprintf(score, sizeof(score), "%d", validGuesses);
            send_line(clientfd, score);
            send_line(clientfd, "GAME OVER");
            return;
        }

        make_hint(buffer, target, hint);
        send_line(clientfd, hint);
    }
}

int main(int argc, char *argv[]) {
    int sockfd, clientfd, portno;
    socklen_t clilen;
    struct sockaddr_in serv_addr, cli_addr;

    if (argc < 2) {
        fprintf(stderr, "Usage: %s port\n", argv[0]);
        exit(1);
    }

    load_words("target.txt", targetWords, &targetCount);
    load_words("guess.txt", guessWords, &guessCount);
    srand((unsigned int)time(NULL));

    portno = atoi(argv[1]);
    /* create, bind, listen and accept using the server-side socket pattern */
    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) error_exit("ERROR opening socket");

    bzero((char *)&serv_addr, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_addr.s_addr = INADDR_ANY;
    serv_addr.sin_port = htons(portno);

    if (bind(sockfd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        error_exit("ERROR on binding");
    }

    listen(sockfd, 5);
    printf("Server listening on port %d\n", portno);

    /* handle one client at a time */
    while (1) {
        clilen = sizeof(cli_addr);
        clientfd = accept(sockfd, (struct sockaddr *)&cli_addr, &clilen);
        if (clientfd < 0) {
            perror("ERROR on accept");
            continue;
        }

        play_game(clientfd);
        close(clientfd);
    }

    close(sockfd);
    return 0;
}

