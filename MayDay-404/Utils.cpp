#include "Utils.h"
#include <iostream>
#include <cstdlib>
#include <ctime>

static bool isSpaceChar(char c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

string trimText(const string& text)
{
    int start = 0;
    int end = (int)text.length() - 1;
    while (start <= end && isSpaceChar(text[start]))
        start++;
    while (end >= start && isSpaceChar(text[end]))
        end--;
    if (start > end)
        return "";
    return text.substr(start, end - start + 1);
}

string toLowerText(const string& text)
{
    string result = text;
    for (int i = 0; i < (int)result.length(); i++)
    {
        if (result[i] >= 'A' && result[i] <= 'Z')
            result[i] = (char)(result[i] + 32);
    }
    return result;
}

string toUpperText(const string& text)
{
    string result = text;
    for (int i = 0; i < (int)result.length(); i++)
    {
        if (result[i] >= 'a' && result[i] <= 'z')
            result[i] = (char)(result[i] - 32);
    }
    return result;
}

bool equalsIgnoreCase(const string& a, const string& b)
{
    return toLowerText(a) == toLowerText(b);
}

bool startsWithIgnoreCase(const string& text, const string& prefix)
{
    if (prefix.length() > text.length())
        return false;
    return toLowerText(text.substr(0, prefix.length())) == toLowerText(prefix);
}

bool containsText(const string& text, const string& part)
{
    return toLowerText(text).find(toLowerText(part)) != string::npos;
}

bool containsChar(const string& text, char c)
{
    for (int i = 0; i < (int)text.length(); i++)
    {
        if (text[i] == c)
            return true;
    }
    return false;
}

// converts text to int, returns false if the text is not a number
bool parseInt(const string& text, int& value)
{
    string t = trimText(text);
    if (t.empty())
        return false;

    int i = 0;
    bool negative = false;
    if (t[0] == '-' || t[0] == '+')
    {
        negative = (t[0] == '-');
        i = 1;
        if (t.length() == 1)
            return false;
    }
    if ((int)t.length() - i > 9)
        return false;

    int result = 0;
    for (; i < (int)t.length(); i++)
    {
        if (t[i] < '0' || t[i] > '9')
            return false;
        result = result * 10 + (t[i] - '0');
    }
    value = negative ? -result : result;
    return true;
}

string intToText(int value)
{
    if (value == 0)
        return "0";
    bool negative = value < 0;
    long long v = value;
    if (negative)
        v = -v;
    string digits = "";
    while (v > 0)
    {
        digits = (char)('0' + (v % 10)) + digits;
        v /= 10;
    }
    if (negative)
        return "-" + digits;
    return digits;
}

string twoDigits(int value)
{
    if (value >= 0 && value < 10)
        return "0" + intToText(value);
    return intToText(value);
}

string signedText(int value)
{
    if (value >= 0)
        return "+" + intToText(value);
    return intToText(value);
}

// gives top/bottom with 2 decimal places, e.g. 6/101 -> "0.06"
string decimalText(int top, int bottom)
{
    if (bottom == 0)
        return "0.00";
    int scaled = (top * 1000 / bottom + 5) / 10;
    return intToText(scaled / 100) + "." + twoDigits(scaled % 100);
}

// splits a line like "A|B|C" into parts, returns how many fields were found
int splitLine(const string& line, char delimiter, string parts[], int maxParts)
{
    int count = 0;
    string current = "";
    for (int i = 0; i < (int)line.length(); i++)
    {
        if (line[i] == delimiter)
        {
            if (count < maxParts)
                parts[count] = trimText(current);
            count++;
            current = "";
        }
        else
        {
            current += line[i];
        }
    }
    if (count < maxParts)
        parts[count] = trimText(current);
    count++;
    return count;
}

string padRight(const string& text, int width)
{
    if ((int)text.length() >= width)
        return text.substr(0, width);
    return text + repeatChar(' ', width - (int)text.length());
}

string repeatChar(char c, int count)
{
    string result = "";
    for (int i = 0; i < count; i++)
        result += c;
    return result;
}

int randomBetween(int low, int high)
{
    if (high <= low)
        return low;
    return low + rand() % (high - low + 1);
}

// today's date in dd-mm-yy form like the leaderboard sample
string todayDate()
{
    time_t now = time(0);
    tm local;
#ifdef _MSC_VER
    localtime_s(&local, &now);
#else
    tm* temp = localtime(&now);
    local = *temp;
#endif
    return twoDigits(local.tm_mday) + "-" + twoDigits(local.tm_mon + 1) + "-" + twoDigits(local.tm_year % 100);
}

// turns dd-mm-yy into a number we can compare (yymmdd)
int dateKey(const string& date)
{
    string parts[3];
    if (splitLine(date, '-', parts, 3) != 3)
        return 0;
    int d = 0, m = 0, y = 0;
    if (!parseInt(parts[0], d) || !parseInt(parts[1], m) || !parseInt(parts[2], y))
        return 0;
    return y * 10000 + m * 100 + d;
}

string readLine(const string& prompt)
{
    cout << prompt;
    string input;
    if (!getline(cin, input))
    {
        cout << "\n\nInput closed. Shutting down MayDay-404.\n";
        exit(0);
    }
    return trimText(input);
}

// "Syntax Sector (West)" -> "Syntax Sector"
string shortName(const string& sectorName)
{
    size_t pos = sectorName.find(" (");
    if (pos == string::npos)
        return sectorName;
    return sectorName.substr(0, pos);
}

// small tag shown on the radar, e.g. [North] or [Tower]
string sectorTag(const string& sectorName)
{
    size_t open = sectorName.find('(');
    size_t close = sectorName.find(')');
    if (open != string::npos && close != string::npos && close > open)
        return sectorName.substr(open + 1, close - open - 1);
    if (containsText(sectorName, "Control Tower"))
        return "Tower";
    if (containsText(sectorName, "Holding"))
        return "Holding";
    if (containsText(sectorName, "Restricted"))
        return "R-Zone";
    size_t space = sectorName.find(' ');
    if (space == string::npos)
        return sectorName;
    return sectorName.substr(0, space);
}

void printBorder()
{
    cout << "+" << repeatChar('=', BOX_WIDTH) << "+\n";
}

void printBoxLine(const string& text)
{
    cout << "|" << padRight(text, BOX_WIDTH) << "|\n";
}

void printBoxTitle(const string& title)
{
    int left = (BOX_WIDTH - (int)title.length()) / 2;
    if (left < 0)
        left = 0;
    printBoxLine(repeatChar(' ', left) + title);
}
