/*
 * Project C-026 : Daily Cash Book
 * Functions : 1) add income / expense with a category
 *             2) show the balance after every entry
 *             3) search entries by category or date
 *             4) print a day or month summary
 * Level up  : cash book is saved in cashbook.txt and loaded at start
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX 1000
#define FILE_NAME "cashbook.txt"

typedef struct {
    int day, month, year;
    char type;              /* 'I' = income, 'E' = expense */
    char category[30];
    double amount;
} Entry;

Entry book[MAX];
int count = 0;

/* ---------- input helpers ---------- */
int readLine(char *buf, int n) {
    if (!fgets(buf, n, stdin)) return 0;
    buf[strcspn(buf, "\r\n")] = '\0';
    return 1;
}

int readInt(const char *prompt, int lo, int hi) {
    char line[64], extra;
    int v;
    for (;;) {
        printf("%s", prompt);
        if (!readLine(line, sizeof line)) exit(0);
        if (sscanf(line, "%d %c", &v, &extra) == 1 && v >= lo && v <= hi) return v;
        printf("  Please enter a number from %d to %d.\n", lo, hi);
    }
}

double readAmount(void) {
    char line[64], extra;
    double v;
    for (;;) {
        printf("Amount (Rs): ");
        if (!readLine(line, sizeof line)) exit(0);
        if (sscanf(line, "%lf %c", &v, &extra) == 1 && v > 0) return v;
        printf("  Please enter an amount greater than 0.\n");
    }
}

void readCategory(char *cat) {
    char line[64];
    for (;;) {
        printf("Category (one word, e.g. Food): ");
        if (!readLine(line, sizeof line)) exit(0);
        if (sscanf(line, "%29s", cat) == 1) return;
        printf("  Category cannot be empty.\n");
    }
}

void readDate(int *d, int *m, int *y) {
    char line[64], extra;
    for (;;) {
        printf("Date (dd-mm-yyyy): ");
        if (!readLine(line, sizeof line)) exit(0);
        if (sscanf(line, "%d-%d-%d %c", d, m, y, &extra) == 3 &&
            *d >= 1 && *d <= 31 && *m >= 1 && *m <= 12 && *y >= 2000 && *y <= 2100)
            return;
        printf("  Invalid date. Use dd-mm-yyyy, e.g. 07-12-2026.\n");
    }
}

int sameText(const char *a, const char *b) {
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
        a++; b++;
    }
    return *a == *b;
}

/* ---------- file save / load ---------- */
void saveToFile(void) {
    FILE *fp = fopen(FILE_NAME, "w");
    if (!fp) { printf("Could not save to %s\n", FILE_NAME); return; }
    for (int i = 0; i < count; i++)
        fprintf(fp, "%d %d %d %c %.2f %s\n", book[i].day, book[i].month, book[i].year,
                book[i].type, book[i].amount, book[i].category);
    fclose(fp);
}

void loadFromFile(void) {
    FILE *fp = fopen(FILE_NAME, "r");
    if (!fp) return;
    Entry e;
    while (count < MAX &&
           fscanf(fp, "%d %d %d %c %lf %29s", &e.day, &e.month, &e.year,
                  &e.type, &e.amount, e.category) == 6)
        book[count++] = e;
    fclose(fp);
}

/* ---------- calculations and printing ---------- */
double balance(void) {
    double b = 0;
    for (int i = 0; i < count; i++)
        b += (book[i].type == 'I') ? book[i].amount : -book[i].amount;
    return b;
}

void printHeader(void) {
    printf("\n%-4s %-12s %-8s %-14s %10s %12s\n", "No.", "Date", "Type", "Category", "Amount", "Balance");
    printf("---- ------------ -------- -------------- ---------- ------------\n");
}

void printEntry(int i, double running) {
    printf("%-4d %02d-%02d-%04d   %-8s %-14s %10.2f %12.2f\n", i + 1,
           book[i].day, book[i].month, book[i].year,
           book[i].type == 'I' ? "Income" : "Expense",
           book[i].category, book[i].amount, running);
}

double runningAt(int idx) {
    double b = 0;
    for (int i = 0; i <= idx; i++)
        b += (book[i].type == 'I') ? book[i].amount : -book[i].amount;
    return b;
}

/* ---------- menu functions ---------- */
void addEntry(void) {
    if (count >= MAX) { printf("Cash book is full.\n"); return; }
    Entry e;
    int t = readInt("Type (1 = Income, 2 = Expense): ", 1, 2);
    e.type = (t == 1) ? 'I' : 'E';
    readCategory(e.category);
    e.amount = readAmount();
    readDate(&e.day, &e.month, &e.year);
    book[count++] = e;
    saveToFile();
    printf("\n  %s of Rs %.2f added under '%s'.\n", t == 1 ? "Income" : "Expense", e.amount, e.category);
    printf("  >> Balance after this entry: Rs %.2f\n", balance());
}

void showBalance(void) {
    double inc = 0, exp = 0;
    for (int i = 0; i < count; i++) {
        if (book[i].type == 'I') inc += book[i].amount; else exp += book[i].amount;
    }
    printf("\nTotal income  : Rs %.2f\nTotal expense : Rs %.2f\nBalance       : Rs %.2f\n", inc, exp, inc - exp);
}

void viewAll(void) {
    if (count == 0) { printf("\nNo entries yet.\n"); return; }
    printHeader();
    for (int i = 0; i < count; i++) printEntry(i, runningAt(i));
}

void searchEntries(void) {
    int how = readInt("Search by (1 = Category, 2 = Date): ", 1, 2), found = 0;
    char cat[30];
    int d = 0, m = 0, y = 0;
    if (how == 1) readCategory(cat); else readDate(&d, &m, &y);
    for (int i = 0; i < count; i++) {
        int match = (how == 1) ? sameText(book[i].category, cat)
                               : (book[i].day == d && book[i].month == m && book[i].year == y);
        if (!match) continue;
        if (!found) printHeader();
        printEntry(i, runningAt(i));
        found++;
    }
    if (!found) printf("\nNo matching entries.\n");
    else printf("\n%d entr%s found.\n", found, found == 1 ? "y" : "ies");
}

void summary(void) {
    int how = readInt("Summary of (1 = Day, 2 = Month): ", 1, 2);
    int d = 0, m, y, n = 0;
    double inc = 0, exp = 0;
    if (how == 1) readDate(&d, &m, &y);
    else {
        m = readInt("Month (1-12): ", 1, 12);
        y = readInt("Year (e.g. 2026): ", 2000, 2100);
    }
    for (int i = 0; i < count; i++) {
        if (book[i].month != m || book[i].year != y) continue;
        if (how == 1 && book[i].day != d) continue;
        if (!n) printHeader();
        printEntry(i, runningAt(i));
        if (book[i].type == 'I') inc += book[i].amount; else exp += book[i].amount;
        n++;
    }
    if (how == 1) printf("\n===== Day summary: %02d-%02d-%04d =====\n", d, m, y);
    else printf("\n===== Month summary: %02d-%04d =====\n", m, y);
    printf("Entries       : %d\nTotal income  : Rs %.2f\nTotal expense : Rs %.2f\nNet           : Rs %.2f\n",
           n, inc, exp, inc - exp);
}

int main(void) {
    loadFromFile();
    printf("=========== DAILY CASH BOOK ===========\n");
    printf("(%d saved entr%s loaded from %s)\n", count, count == 1 ? "y" : "ies", FILE_NAME);
    for (;;) {
        printf("\n1. Add income / expense\n2. Show balance\n3. Search entries\n"
               "4. Day / month summary\n5. View all entries\n0. Exit\n");
        int c = readInt("Choice: ", 0, 5);
        if (c == 0) { printf("Saved. Goodbye!\n"); break; }
        if (c == 1) addEntry();
        else if (c == 2) showBalance();
        else if (c == 3) searchEntries();
        else if (c == 4) summary();
        else viewAll();
    }
    return 0;
}