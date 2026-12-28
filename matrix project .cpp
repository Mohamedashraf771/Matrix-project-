// CSE231s - Matrix calculator. Compile this file by itself.
#include <iostream>
#include <string>
#include <sstream>
#include <iomanip>
#include <cstdlib>
using namespace std;

const int LIMIT = 100;

// Shared data. A real number has an imaginary part of zero.
class Number {
public:
    float re, im;
    Number(float real = 0, float imaginary = 0) {
        re = real;
        im = imaginary;
    }
};

class Matrix {
public:
    int rows = 0, cols = 0;
    Number cell[LIMIT][LIMIT];
};

// Part 1 - Input and output
bool readFloat(string s, float &value) {
    int n = s.length();
    int start = 0, dots = 0, digits = 0;
    if (n == 0) return false;
    if (s[0] == '+' || s[0] == '-') start = 1;
    for (int i = start; i < n; i++) {
        if (s[i] == '.') dots++;
        else if (s[i] >= '0' && s[i] <= '9') digits++;
        else return false;
    }
    if (dots > 1 || digits == 0) return false;
    value = atof(s.c_str());
    return true;
}

// Examples: -2.5, i, -i, 3i, 2-3i
bool readNumber(string s, Number &x) {
    x = Number();
    int n = s.length();
    if (n == 0) return false;
    if (s[n-1] != 'i') return readFloat(s, x.re);

    s = s.substr(0, n-1);
    // Skip the leading sign when looking for the two parts.
    for (int i = 1; i < n-1; i++) {
        if (s[i] == '+' || s[i] == '-') {
            if (!readFloat(s.substr(0, i), x.re)) return false;
            s = s.substr(i);
            break;
        }
    }
    if (s == "" || s == "+") x.im = 1;
    else if (s == "-") x.im = -1;
    else return readFloat(s, x.im);
    return true;
}

bool parseMatrix(string line, Matrix &a) {
    int n = line.length();
    if (n < 3 || line[0] != '[' || line[n-1] != ']') return false;
    int row = 0, col = 0, start = 1;
    for (int i = 1; i < n; i++) {
        char c = line[i];
        if (c == ']' && i != n-1) return false;
        if (c == ' ' || c == ';' || c == ']') {
            if (row >= LIMIT || col >= LIMIT) return false;
            string token = line.substr(start, i-start);
            if (!readNumber(token, a.cell[row][col])) return false;
            col++;
            start = i+1;
            if (c != ' ') {
                if (row == 0) a.cols = col;
                if (col != a.cols) return false;
                row++;
                col = 0;
            }
        }
    }
    a.rows = row;
    return true;
}

// Display up to four decimal places, without trailing zeros.
string decimal(float x) {
    ostringstream out;
    out << fixed << setprecision(4) << x;
    string s = out.str();
    int end = s.length();
    while (end > 0 && s[end-1] == '0') end--;
    if (end > 0 && s[end-1] == '.') end--;
    s = s.substr(0, end);
    if (s == "-0") return "0";
    return s;
}

string showNumber(Number x) {
    string real = decimal(x.re), imag = decimal(x.im);
    if (imag == "0") return real;
    if (real == "0") return imag + "i";
    if (x.im > 0) return real + "+" + imag + "i";
    return real + imag + "i";
}

string showMatrix(Matrix &a) {
    string result = "[";
    for (int i = 0; i < a.rows; i++) {
        if (i > 0) result += ";";
        for (int j = 0; j < a.cols; j++) {
            if (j > 0) result += " ";
            result += showNumber(a.cell[i][j]);
        }
    }
    return result + "]";
}

// Part 2 - Addition, subtraction and transpose
Number plusNumber(Number a, Number b) {
    return Number(a.re + b.re, a.im + b.im);
}

Number minusNumber(Number a, Number b) {
    return Number(a.re - b.re, a.im - b.im);
}

bool addOrSubtract(Matrix &a, Matrix &b, char op, Matrix &answer) {
    if (a.rows != b.rows || a.cols != b.cols) return false;
    answer.rows = a.rows;
    answer.cols = a.cols;
    for (int i = 0; i < a.rows; i++) {
        for (int j = 0; j < a.cols; j++) {
            if (op == '+')
                answer.cell[i][j] = plusNumber(a.cell[i][j], b.cell[i][j]);
            else
                answer.cell[i][j] = minusNumber(a.cell[i][j], b.cell[i][j]);
        }
    }
    return true;
}

void transpose(Matrix &a, Matrix &answer) {
    answer.rows = a.cols;
    answer.cols = a.rows;
    for (int i = 0; i < a.rows; i++)
        for (int j = 0; j < a.cols; j++)
            answer.cell[j][i] = a.cell[i][j];
}

// Part 3 - Multiplication, power and determinant
Number product(Number a, Number b) {
    return Number(a.re*b.re - a.im*b.im, a.re*b.im + a.im*b.re);
}

bool multiply(Matrix &a, Matrix &b, Matrix &answer) {
    if (a.cols != b.rows) return false;
    answer.rows = a.rows;
    answer.cols = b.cols;
    for (int i = 0; i < a.rows; i++) {
        for (int j = 0; j < b.cols; j++) {
            Number sum;
            for (int k = 0; k < a.cols; k++) {
                Number term = product(a.cell[i][k], b.cell[k][j]);
                sum = plusNumber(sum, term);
            }
            answer.cell[i][j] = sum;
        }
    }
    return true;
}

void identityMatrix(int n, Matrix &a) {
    a.rows = n;
    a.cols = n;
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++)
            a.cell[i][j] = Number(i == j, 0);
}

bool power(Matrix &a, int p, Matrix &answer) {
    if (a.rows != a.cols || p <= 0) return false;
    Matrix base = a, temp;
    identityMatrix(a.rows, answer);
    // Example: A^5 = A * (A^2)^2. Each round halves the exponent.
    while (p > 0) {
        if (p % 2 == 1) {
            multiply(answer, base, temp);
            answer = temp;
        }
        p = p / 2;
        if (p > 0) {
            multiply(base, base, temp);
            base = temp;
        }
    }
    return true;
}

// Shared row operations for parts 3 and 4.
double sizeSquared(Number x) {
    double r = x.re, i = x.im;
    return r*r + i*i;
}

Number quotient(Number a, Number b) {
    // Multiply numerator and denominator by the conjugate of b.
    double r = b.re, i = b.im, d = sizeSquared(b);
    float real = (a.re*r + a.im*i) / d;
    float imag = (a.im*r - a.re*i) / d;
    return Number(real, imag);
}

int pivotRow(Matrix &a, int k) {
    int best = k;
    for (int i = k+1; i < a.rows; i++)
        if (sizeSquared(a.cell[i][k]) > sizeSquared(a.cell[best][k]))
            best = i;
    return best;
}

// Compare with the original column, so a tiny column can still be valid.
// A relative tolerance of 0.000001 is squared because we use sizeSquared.
bool zeroPivot(Matrix &original, int k, Number pivot) {
    double largest = 0;
    for (int i = 0; i < original.rows; i++) {
        double size = sizeSquared(original.cell[i][k]);
        if (size > largest) largest = size;
    }
    return sizeSquared(pivot) <= largest * 1e-12;
}

void swapRows(Matrix &a, int x, int y) {
    for (int j = 0; j < a.cols; j++) {
        Number temp = a.cell[x][j];
        a.cell[x][j] = a.cell[y][j];
        a.cell[y][j] = temp;
    }
}

// Row i becomes row i minus factor times row k.
void subtractRow(Matrix &a, int i, int k, Number factor) {
    for (int j = 0; j < a.cols; j++) {
        Number term = product(factor, a.cell[k][j]);
        a.cell[i][j] = minusNumber(a.cell[i][j], term);
    }
}

bool determinant(Matrix &input, Number &det) {
    if (input.rows != input.cols) return false;
    Matrix a = input;
    det = Number(1);
    for (int k = 0; k < a.rows; k++) {
        int best = pivotRow(a, k);
        if (zeroPivot(input, k, a.cell[best][k])) {
            det = Number(0);
            return true;
        }
        if (best != k) {
            swapRows(a, best, k);
            det = product(det, Number(-1));
        }
        Number pivot = a.cell[k][k];
        det = product(det, pivot);
        // Make all entries below this pivot zero.
        for (int i = k+1; i < a.rows; i++) {
            Number factor = quotient(a.cell[i][k], pivot);
            subtractRow(a, i, k, factor);
        }
    }
    return true;
}

// Part 4 - Inverse and division
void divideRow(Matrix &a, int row, Number pivot) {
    for (int j = 0; j < a.cols; j++)
        a.cell[row][j] = quotient(a.cell[row][j], pivot);
}

bool inverse(Matrix &input, Matrix &answer) {
    if (input.rows != input.cols) return false;
    Matrix a = input;
    identityMatrix(a.rows, answer);
    // Do every operation on both sides: [A | I] becomes [I | inverse].
    for (int k = 0; k < a.rows; k++) {
        int best = pivotRow(a, k);
        if (zeroPivot(input, k, a.cell[best][k])) return false;
        swapRows(a, best, k);
        swapRows(answer, best, k);
        Number pivot = a.cell[k][k];
        divideRow(a, k, pivot);
        divideRow(answer, k, pivot);
        for (int i = 0; i < a.rows; i++) {
            if (i != k) {
                Number factor = a.cell[i][k];
                subtractRow(a, i, k, factor);
                subtractRow(answer, i, k, factor);
            }
        }
    }
    return true;
}

bool divide(Matrix &a, Matrix &b, Matrix &answer) {
    Matrix inv;
    if (a.cols != b.rows || !inverse(b, inv)) return false;
    return multiply(a, inv, answer);
}

// Part 1 - Program control
bool calculate(Matrix &a, string op, string second, string &output) {
    Matrix b, answer;
    if (op == "+" || op == "-" || op == "*" || op == "/") {
        if (!parseMatrix(second, b)) return false;
        if (op == "+" || op == "-") {
            if (!addOrSubtract(a, b, op[0], answer)) return false;
        } else if (op == "*") {
            if (!multiply(a, b, answer)) return false;
        } else if (!divide(a, b, answer)) return false;
    } else if (op == "T") {
        transpose(a, answer);
    } else if (op == "D") {
        Number det;
        if (!determinant(a, det)) return false;
        output = showNumber(det);
        return true;
    } else if (op == "I") {
        if (!inverse(a, answer)) return false;
    } else if (op == "^") {
        int p = 0;
        for (int i = 0; i < int(second.length()); i++) {
            if (second[i] < '0' || second[i] > '9') return false;
            int digit = second[i] - '0';
            // Check the 32-bit integer limit before multiplying by ten.
            if (p > (2147483647 - digit) / 10) return false;
            p = p * 10 + digit;
        }
        if (!power(a, p, answer)) return false;
    } else return false;
    output = showMatrix(answer);
    return true;
}

int main() {
    string first, op, second, output;
    getline(cin, first);
    Matrix a;
    if (!parseMatrix(first, a)) {
        cout << "ERROR";
        return 0;
    }
    getline(cin, op);
    if (op == "+" || op == "-" || op == "*" || op == "/" || op == "^")
        getline(cin, second);
    if (calculate(a, op, second, output)) cout << output;
    else cout << "ERROR";
    return 0;
}
