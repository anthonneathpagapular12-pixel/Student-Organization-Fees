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

struct Member {
    char name[NAME_LEN];
    int yearLevel;
    float amountPaid;
};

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

/* Shows all member records in columns. */
void displayMembers(const struct Member list[], int count) {
    int i;
    if (count == 0) {
        printf("\nNo member records found.\n");
        return;
    }
    printf("\n%-4s %-30s %-12s %-14s %-14s\n", "No.", "Member", "Year Level", "Amount Paid", "Balance");
    printf("--------------------------------------------------------------------------\n");
    for (i = 0; i < count; i++)
        printf("%-4d %-30s %-12d PHP %-10.2f PHP %-10.2f\n",
               i + 1, list[i].name, list[i].yearLevel,
               list[i].amountPaid, ORG_FEE - list[i].amountPaid);
}

/* Adds a member and updates the count using a pointer. */
void addMember(struct Member list[], int *count) {
    char name[NAME_LEN];
    if (*count >= MAX_MEMBERS) {
        printf("The member list is full. Cannot add another record.\n");
        return;
    }
    readText("Enter member name: ", name, sizeof(name));
    if (strlen(name) == 0) {
        printf("Name cannot be empty.\n");
        return;
    }
    properCase(name);
    strcpy(list[*count].name, name);
    list[*count].yearLevel = readInt("Enter year level (1-4): ", MIN_YEAR, MAX_YEAR);
    list[*count].amountPaid = readPayment("Enter amount paid (0-500): PHP ");
    (*count)++;
    printf("Member added successfully.\n");
}

/* Changes the selected member using a pointer and the arrow operator. */
void updateMember(struct Member *p) {
    int choice;
    char name[NAME_LEN];
    printf("1. Member name\n2. Year level\n3. Amount paid\n");
    choice = readInt("Choose field: ", 1, 3);
    if (choice == 1) {
        readText("Enter new member name: ", name, sizeof(name));
        if (strlen(name) == 0) {
            printf("Name cannot be empty. Update cancelled.\n");
            return;
        }
        properCase(name);
        strcpy(p->name, name);
    } else if (choice == 2) {
        p->yearLevel = readInt("Enter new year level (1-4): ", MIN_YEAR, MAX_YEAR);
    } else {
        p->amountPaid = readPayment("Enter new amount paid (0-500): PHP ");
    }
    printf("Record updated successfully.\n");
}

/* Checks the selected record number, then calls the update function. */
void chooseUpdate(struct Member list[], int count) {
    int pos;
    if (count == 0) {
        printf("There are no records to update.\n");
        return;
    }
    displayMembers(list, count);
    pos = readInt("Enter record number to update: ", 1, count) - 1;
    updateMember(&list[pos]);
}

/* Deletes a member and shifts the remaining records up. */
void deleteMember(struct Member list[], int *count) {
    int pos, i;
    if (*count == 0) {
        printf("There are no records to delete.\n");
        return;
    }
    displayMembers(list, *count);
    pos = readInt("Enter record number to delete: ", 1, *count) - 1;
    for (i = pos; i < *count - 1; i++)
        list[i] = list[i + 1];
    (*count)--;
    printf("Record deleted successfully.\n");
}

/* Searches for a member using all or part of the name. */
void searchMember(const struct Member list[], int count) {
    char key[NAME_LEN], lowerName[NAME_LEN], lowerKey[NAME_LEN];
    int i, found = 0;
    if (count == 0) {
        printf("There are no records to search.\n");
        return;
    }
    readText("Enter all or part of a member name: ", key, sizeof(key));
    lowerCopy(key, lowerKey);
    printf("\nSearch results:\n");
    for (i = 0; i < count; i++) {
        lowerCopy(list[i].name, lowerName);
        if (strstr(lowerName, lowerKey) != NULL) {
            printf("%-30s Year %d  Paid PHP %.2f  Balance PHP %.2f\n",
                   list[i].name, list[i].yearLevel, list[i].amountPaid,
                   ORG_FEE - list[i].amountPaid);
            found = 1;
        }
    }
    if (!found) printf("No matching member found.\n");
}

/* Sorts the records by member name. The whole structure is swapped. */
void sortByName(struct Member list[], int count) {
    int i, j;
    struct Member temp;
    for (i = 0; i < count - 1; i++)
        for (j = 0; j < count - i - 1; j++)
            if (strcmp(list[j].name, list[j + 1].name) > 0) {
                temp = list[j];
                list[j] = list[j + 1];
                list[j + 1] = temp;
            }
    printf("Records sorted by member name (A-Z).\n");
}

/* Sorts the records by amount paid. The whole structure is swapped. */
void sortByPayment(struct Member list[], int count) {
    int i, j;
    struct Member temp;
    for (i = 0; i < count - 1; i++)
        for (j = 0; j < count - i - 1; j++)
            if (list[j].amountPaid > list[j + 1].amountPaid) {
                temp = list[j];
                list[j] = list[j + 1];
                list[j + 1] = temp;
            }
    printf("Records sorted by amount paid (lowest to highest).\n");
}

/* Shows members who still have a balance to pay. */
void listUnpaid(const struct Member list[], int count) {
    int i, found = 0;
    printf("\nMEMBERS WITH UNPAID BALANCE\n");
    printf("%-30s %-12s %-14s %-14s\n", "Member", "Year Level", "Amount Paid", "Balance");
    for (i = 0; i < count; i++) {
        if (list[i].amountPaid < ORG_FEE) {
            printf("%-30s %-12d PHP %-10.2f PHP %-10.2f\n",
                   list[i].name, list[i].yearLevel, list[i].amountPaid,
                   ORG_FEE - list[i].amountPaid);
            found = 1;
        }
    }
    if (!found) printf("All members have fully paid.\n");
}

/* Displays the menu and repeats until the user chooses Exit. */
int main(void) {
    struct Member members[MAX_MEMBERS] = {
        {"Ana Santos", 1, 500.0f},
        {"Mark Dela Cruz", 2, 300.0f},
        {"Jessa Mae Flores", 1, 0.0f},
        {"John Reyes", 3, 450.0f},
        {"Mika Garcia", 4, 500.0f}
    };
    int n = 5, choice;
    do {
        printf("\n===== STUDENT ORGANIZATION FEES =====\n");
        printf("1. Add member\n2. Display all members\n3. Update member\n");
        printf("4. Delete member\n5. Search member\n6. Sort by name (A-Z)\n");
        printf("7. Sort by amount paid\n8. List members with unpaid balance\n9. Exit\n");
        choice = readMenuChoice();
        switch (choice) {
            case 1: addMember(members, &n); break;
            case 2: displayMembers(members, n); break;
            case 3: chooseUpdate(members, n); break;
            case 4: deleteMember(members, &n); break;
            case 5: searchMember(members, n); break;
            case 6: sortByName(members, n); break;
            case 7: sortByPayment(members, n); break;
            case 8: listUnpaid(members, n); break;
            case 9: printf("Thank you. Program ended.\n"); break;
            default: printf("Invalid menu choice.\n");
        }
    } while (choice != 9);
    return 0;
}
