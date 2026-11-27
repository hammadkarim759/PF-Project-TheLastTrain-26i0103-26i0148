#include "util.h"
#include "config.h"
#include <iostream>
#include <fstream>
#include <cstring>
#include <cctype>

// Primitive helper utilities, clamping, and screen control

static char g_message[MESSAGE_BUFFER_LEN] = "";

int clampInt(int val, int minVal, int maxVal) {
    if (val < minVal) return minVal;
    if (val > maxVal) return maxVal;
    return val;
}

void trimWhitespace(char* str) {
    if (str == nullptr) return;

    int len = (int)strlen(str);
    int start = 0;
    while (start < len && isspace((unsigned char)str[start])) start++;

    int end = len - 1;
    while (end >= start && isspace((unsigned char)str[end])) end--;

    int n = 0;
    for (int i = start; i <= end; i++) {
        str[n] = str[i];
        n++;
    }
    str[n] = '\0';
}

bool stringEquals(const char* a, const char* b) {
    if (a == nullptr || b == nullptr) return false;
    return strcmp(a, b) == 0;
}

void printHeader(const char* title) {
    std::cout << "\n========================================\n";
    std::cout << " " << title << "\n";
    std::cout << "========================================\n";
}

void clearScreen() {
    std::cout << "\033[2J\033[H";
}

bool fileExists(const char* filename) {
    if (filename == nullptr) return false;
    std::ifstream file(filename);
    return file.is_open();
}

void setMessage(const char* text) {
    g_message[0] = '\0';
    appendMessage(text);
}

void appendMessage(const char* text) {
    if (text == nullptr) return;
    int used = (int)strlen(g_message);
    int space = MESSAGE_BUFFER_LEN - 1 - used;
    if (space <= 0) return;
    strncat(g_message, text, space);
}

void appendMessageInt(int value) {
    char digits[16];
    int n = 0;
    bool negative = value < 0;
    long v = negative ? -(long)value : (long)value;

    if (v == 0) digits[n++] = '0';
    while (v > 0 && n < 15) {
        digits[n++] = (char)('0' + (v % 10));
        v = v / 10;
    }

    char out[20];
    int o = 0;
    if (negative) out[o++] = '-';
    while (n > 0) out[o++] = digits[--n];
    out[o] = '\0';
    appendMessage(out);
}

void showMessage() {
    if (g_message[0] != '\0') {
        std::cout << "\n" << g_message;
    }
    g_message[0] = '\0';
}

