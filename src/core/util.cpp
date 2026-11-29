#include "util.h"
#include <iostream>
using namespace std;

// Primitive helper utilities, clamping, and screen control

int clampInt(int val, int minVal, int maxVal) {
    if (val < minVal) return minVal;
    if (val > maxVal) return maxVal;
    return val;
}

void trimWhitespace(char* str) {
    if (str == NULL) return;

    int length = 0;
    while (str[length] != '\0')
    {
        length++;
    }

// it'll cut the extra character from the backk
    while (length > 0 && (str[length - 1] == ' ' || str[length - 1] == '\t' || str[length - 1] == '\r' || str[length - 1] == '\n'))
    {
        length--;
    }
    str[length] = '\0';

// first real characterr to be find here
    int start = 0;
    while (str[start] == ' ' || str[start] == '\t')
    {
        start++;
    }

// move to left
    int i = 0;
    while (str[start + i] != '\0')
    {
        str[i] = str[start + i];
        i++;
    }
    str[i] = '\0';
}

bool stringEquals(const char* a, const char* b)
{
    if (a == NULL || b == NULL)
    {
        return false;
    }

    int i = 0;
    while (a[i] != '\0' && b[i] != '\0' && a[i] == b[i])
    {
        i++;
    }

    if (a[i] == b[i])
    {
        return true;
    }

    return false;
}

void printHeader(const char* title)
{
    cout << "========================================" << endl;
    cout << " " << title << "\n";
    cout << "========================================" << endl;
}

void clearScreen()
{
	cout << "\033[2J\033[1;1H";
	cout.flush();
} 