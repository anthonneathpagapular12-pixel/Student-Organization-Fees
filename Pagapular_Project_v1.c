#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>
#include <errno.h>

#define MAX_MEMBERS 100
#define NAME_LEN 60
#define ORG_FEE 500.0f
#define MIN_YEAR 1
#define MAX_YEAR 4

char names[MAX_MEMBERS][NAME_LEN];
int years[MAX_MEMBERS];
float paid[MAX_MEMBERS];
int n = 5;

/* Gets text from the user and checks if it fits in the array. */
void readText(const char *prompt, char dest[], int size) {
    while (1) {
        size_t len;
        int ch;
        printf("%s", prompt);
        if (fgets(dest, size, stdin) == NULL) {
            dest[0] = '\0';
            return;
        }
        len = strlen(dest);
        if (len > 0 && dest[len - 1] == '\n') {
            dest[len - 1] = '\0';
            break;
        }
        if (feof(stdin)) break;
        while ((ch = getchar()) != '\n' && ch != EOF) {}
        printf("Text is too long. Please try again (maximum %d characters).\n", size - 1);
    }
}

/* Gets a number and checks if it is in the allowed range. */
int readInt(const char *prompt, int min, int max) {
    char line[80], *end;
    long value;
    while (1) {
        readText(prompt, line, sizeof(line));
        errno = 0;
        value = strtol(line, &end, 10);
        while (isspace((unsigned char)*end)) end++;
        if (line[0] != '\0' && *end == '\0' && errno == 0 && value >= min && value <= max)
            return (int)value;
        printf("Invalid input. Enter a whole number from %d to %d.\n", min, max);
    }
}

/* Gets the payment amount and checks that it is valid. */
float readPayment(const char *prompt) {
    char line[80], *end;
    float value;
    while (1) {
        readText(prompt, line, sizeof(line));
        errno = 0;
        value = strtof(line, &end);
        while (isspace((unsigned char)*end)) end++;
        if (line[0] != '\0' && *end == '\0' && errno == 0 &&
            value >= 0.0f && value <= ORG_FEE)
            return value;
        printf("Invalid amount. Enter a value from 0 to %.2f.\n", ORG_FEE);
    }
}

/* Gets the menu choice. An invalid choice goes back to the menu. */
int readMenuChoice(void) {
    char line[80], *end;
    long value;
    readText("Enter choice (1-9): ", line, sizeof(line));
    errno = 0;
    value = strtol(line, &end, 10);
    while (isspace((unsigned char)*end)) end++;
    if (line[0] != '\0' && *end == '\0' && errno == 0 && value >= 1 && value <= 9)
        return (int)value;
    printf("Invalid menu choice. Please choose from 1 to 9.\n");
    return 0;
}

/* Makes the first letter of each name word uppercase. */
void properCase(char text[]) {
    int i, newWord = 1;
    for (i = 0; text[i] != '\0'; i++) {
        unsigned char c = (unsigned char)text[i];
        if (isalpha(c)) {
            text[i] = (char)(newWord ? toupper(c) : tolower(c));
            newWord = 0;
        } else if (isspace(c) || c == '-' || c == '\'') {
            newWord = 1;
        }
    }
}

/* Changes a copy of the text to lowercase for searching. */
void lowerCopy(const char source[], char dest[]) {
    int i;
    strcpy(dest, source);
    for (i = 0; dest[i] != '\0'; i++)
        dest[i] = (char)tolower((unsigned char)dest[i]);
}

/* Shows all saved member records. */
void displayMembers(int count) {
    int i;
    if (count == 0) {
        printf("\nNo member records found.\n");
        return;
    }
    printf("\n%-4s %-30s %-12s %-14s %-14s\n", "No.", "Member", "Year Level", "Amount Paid", "Balance");
    printf("--------------------------------------------------------------------------\n");
    for (i = 0; i < count; i++)
        printf("%-4d %-30s %-12d PHP %-10.2f PHP %-10.2f\n",
               i + 1, names[i], years[i], paid[i], ORG_FEE - paid[i]);
}

/* Adds a new member to the list. */
void addMember(void) {
    char name[NAME_LEN];
    if (n >= MAX_MEMBERS) {
        printf("The member list is full. Cannot add another record.\n");
        return;
    }
    readText("Enter member name: ", name, sizeof(name));
    if (strlen(name) == 0) {
        printf("Name cannot be empty.\n");
        return;
    }
    properCase(name);
    strcpy(names[n], name);
    years[n] = readInt("Enter year level (1-4): ", MIN_YEAR, MAX_YEAR);
    paid[n] = readPayment("Enter amount paid (0-500): PHP ");
    n++;
    printf("Member added successfully.\n");
}

/* Lets the user change a member name, year level, or payment. */
void updateMember(void) {
    int pos, choice;
    char name[NAME_LEN];
    if (n == 0) {
        printf("There are no records to update.\n");
        return;
    }
    displayMembers(n);
    pos = readInt("Enter record number to update: ", 1, n) - 1;
    printf("1. Member name\n2. Year level\n3. Amount paid\n");
    choice = readInt("Choose field: ", 1, 3);
    if (choice == 1) {
        readText("Enter new member name: ", name, sizeof(name));
        if (strlen(name) == 0) {
            printf("Name cannot be empty. Update cancelled.\n");
            return;
        }
        properCase(name);
        strcpy(names[pos], name);
    } else if (choice == 2) {
        years[pos] = readInt("Enter new year level (1-4): ", MIN_YEAR, MAX_YEAR);
    } else {
        paid[pos] = readPayment("Enter new amount paid (0-500): PHP ");
    }
    printf("Record updated successfully.\n");
}

/* Deletes a member and moves the next records up. */
void deleteMember(void) {
    int pos, i;
    if (n == 0) {
        printf("There are no records to delete.\n");
        return;
    }
    displayMembers(n);
    pos = readInt("Enter record number to delete: ", 1, n) - 1;
    for (i = pos; i < n - 1; i++) {
        strcpy(names[i], names[i + 1]);
        years[i] = years[i + 1];
        paid[i] = paid[i + 1];
    }
    n--;
    printf("Record deleted successfully.\n");
}

/* Searches for a member using all or part of the name. */
void searchMember(void) {
    char key[NAME_LEN], lowerName[NAME_LEN], lowerKey[NAME_LEN];
    int i, found = 0;
    if (n == 0) {
        printf("There are no records to search.\n");
        return;
    }
    readText("Enter all or part of a member name: ", key, sizeof(key));
    lowerCopy(key, lowerKey);
    printf("\nSearch results:\n");
    for (i = 0; i < n; i++) {
        lowerCopy(names[i], lowerName);
        if (strstr(lowerName, lowerKey) != NULL) {
            printf("%-30s Year %d  Paid PHP %.2f  Balance PHP %.2f\n",
                   names[i], years[i], paid[i], ORG_FEE - paid[i]);
            found = 1;
        }
    }
    if (!found) printf("No matching member found.\n");
}

/* Arranges the members by name from A to Z. */
void sortByName(void) {
    int i, j, tempYear;
    float tempPaid;
    char tempName[NAME_LEN];
    for (i = 0; i < n - 1; i++)
        for (j = 0; j < n - i - 1; j++)
            if (strcmp(names[j], names[j + 1]) > 0) {
                strcpy(tempName, names[j]);
                strcpy(names[j], names[j + 1]);
                strcpy(names[j + 1], tempName);
                tempYear = years[j]; years[j] = years[j + 1]; years[j + 1] = tempYear;
                tempPaid = paid[j]; paid[j] = paid[j + 1]; paid[j + 1] = tempPaid;
            }
    printf("Records sorted by member name (A-Z).\n");
}

/* Arranges members by payment from lowest to highest. */
void sortByPayment(void) {
    int i, j, tempYear;
    float tempPaid;
    char tempName[NAME_LEN];
    for (i = 0; i < n - 1; i++)
        for (j = 0; j < n - i - 1; j++)
            if (paid[j] > paid[j + 1]) {
                strcpy(tempName, names[j]);
                strcpy(names[j], names[j + 1]);
                strcpy(names[j + 1], tempName);
                tempYear = years[j]; years[j] = years[j + 1]; years[j + 1] = tempYear;
                tempPaid = paid[j]; paid[j] = paid[j + 1]; paid[j + 1] = tempPaid;
            }
    printf("Records sorted by amount paid (lowest to highest).\n");
}

/* Shows members who still have a balance to pay. */
void listUnpaid(void) {
    int i, found = 0;
    printf("\nMEMBERS WITH UNPAID BALANCE\n");
    printf("%-30s %-12s %-14s %-14s\n", "Member", "Year Level", "Amount Paid", "Balance");
    for (i = 0; i < n; i++) {
        if (paid[i] < ORG_FEE) {
            printf("%-30s %-12d PHP %-10.2f PHP %-10.2f\n",
                   names[i], years[i], paid[i], ORG_FEE - paid[i]);
            found = 1;
        }
    }
    if (!found) printf("All members have fully paid.\n");
}

/* Shows the menu until the user chooses to exit. */
int main(void) {
    int choice;
    strcpy(names[0], "Ana Santos"); years[0] = 1; paid[0] = 500.0f;
    strcpy(names[1], "Mark Dela Cruz"); years[1] = 2; paid[1] = 300.0f;
    strcpy(names[2], "Jessa Mae Flores"); years[2] = 1; paid[2] = 0.0f;
    strcpy(names[3], "John Reyes"); years[3] = 3; paid[3] = 450.0f;
    strcpy(names[4], "Mika Garcia"); years[4] = 4; paid[4] = 500.0f;

    do {
        printf("\n===== STUDENT ORGANIZATION FEES =====\n");
        printf("1. Add member\n2. Display all members\n3. Update member\n");
        printf("4. Delete member\n5. Search member\n6. Sort by name (A-Z)\n");
        printf("7. Sort by amount paid\n8. List members with unpaid balance\n9. Exit\n");
        choice = readMenuChoice();
        switch (choice) {
            case 1: addMember(); break;
            case 2: displayMembers(n); break;
            case 3: updateMember(); break;
            case 4: deleteMember(); break;
            case 5: searchMember(); break;
            case 6: sortByName(); break;
            case 7: sortByPayment(); break;
            case 8: listUnpaid(); break;
            case 9: printf("Thank you. Program ended.\n"); break;
            default: printf("Invalid menu choice.\n");
        }
    } while (choice != 9);
    return 0;
}
