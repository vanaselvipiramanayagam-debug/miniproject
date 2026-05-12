// Bank-account program reads a random-access file sequentially,
// updates data already written to the file, creates new data to
// be placed in the file, and deletes data previously in the file.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_RECORDS 100

// clientData structure definition
struct clientData
{
    unsigned int acctNum; // account number
    char lastName[15];    // account last name
    char firstName[10];   // account first name
    double balance;       // account balance
};                        // end structure clientData

// prototypes
unsigned int enterChoice(void);
void textFile(FILE *readPtr);
void updateRecord(FILE *fPtr);
void newRecord(FILE *fPtr);
void deleteRecord(FILE *fPtr);
void listRecords(FILE *fPtr);
void searchLastName(FILE *fPtr);
void initializeFile(FILE *fPtr);
int readUintInRange(const char *prompt, unsigned int *value, unsigned int min, unsigned int max);
int readDouble(const char *prompt, double *value);
void flushInput(void);

int main(int argc, char *argv[])
{
    FILE *cfPtr;         // credit.dat file pointer
    unsigned int choice; // user's choice

    // open or create the file
    cfPtr = fopen("credit.dat", "rb+");
    if (cfPtr == NULL)
    {
        cfPtr = fopen("credit.dat", "wb+");
        if (cfPtr == NULL)
        {
            printf("%s: File could not be opened.\n", argv[0]);
            exit(EXIT_FAILURE);
        }
        initializeFile(cfPtr);
    }

    // enable user to specify action
    while ((choice = enterChoice()) != 7)
    {
        switch (choice)
        {
        case 1:
            textFile(cfPtr);
            break;
        case 2:
            updateRecord(cfPtr);
            break;
        case 3:
            newRecord(cfPtr);
            break;
        case 4:
            deleteRecord(cfPtr);
            break;
        case 5:
            listRecords(cfPtr);
            break;
        case 6:
            searchLastName(cfPtr);
            break;
        default:
            puts("Incorrect choice");
            break;
        }
    }

    fclose(cfPtr); // fclose closes the file
    return 0;
} // end main

void initializeFile(FILE *fPtr)
{
    struct clientData blankClient = {0, "", "", 0.0};
    unsigned int i;

    rewind(fPtr);
    for (i = 0; i < MAX_RECORDS; ++i)
    {
        fwrite(&blankClient, sizeof(struct clientData), 1, fPtr);
    }
    fflush(fPtr);
} // end function initializeFile

// create formatted text file for printing
void textFile(FILE *readPtr)
{
    FILE *writePtr; // accounts.txt file pointer
    int result;     // used to test whether fread read any bytes
    struct clientData client = {0, "", "", 0.0};

    if ((writePtr = fopen("accounts.txt", "w")) == NULL)
    {
        puts("File could not be opened.");
        return;
    }

    rewind(readPtr);
    fprintf(writePtr, "%-6s%-16s%-11s%10s\n", "Acct", "Last Name", "First Name", "Balance");

    while ((result = fread(&client, sizeof(struct clientData), 1, readPtr)) == 1)
    {
        if (client.acctNum != 0)
        {
            fprintf(writePtr, "%-6d%-16s%-11s%10.2f\n", client.acctNum, client.lastName, client.firstName,
                    client.balance);
        }
    }

    fclose(writePtr);
    puts("Text file accounts.txt created.");
} // end function textFile

// update balance in record
void updateRecord(FILE *fPtr)
{
    unsigned int account; // account number
    double transaction;   // transaction amount
    struct clientData client = {0, "", "", 0.0};

    if (!readUintInRange("Enter account to update (1 - 100): ", &account, 1, MAX_RECORDS))
    {
        puts("Invalid account number.");
        return;
    }

    fseek(fPtr, (account - 1) * sizeof(struct clientData), SEEK_SET);
    fread(&client, sizeof(struct clientData), 1, fPtr);

    if (client.acctNum == 0)
    {
        printf("Account #%d has no information.\n", account);
        return;
    }

    printf("%-6d%-16s%-11s%10.2f\n\n", client.acctNum, client.lastName, client.firstName, client.balance);

    if (!readDouble("Enter charge (+) or payment (-): ", &transaction))
    {
        puts("Invalid transaction amount.");
        return;
    }

    client.balance += transaction;
    printf("Updated account: %-6d%-16s%-11s%10.2f\n", client.acctNum, client.lastName, client.firstName, client.balance);

    fseek(fPtr, -(long) sizeof(struct clientData), SEEK_CUR);
    fwrite(&client, sizeof(struct clientData), 1, fPtr);
    fflush(fPtr);
} // end function updateRecord

// delete an existing record
void deleteRecord(FILE *fPtr)
{
    struct clientData client;                        // stores record read from file
    struct clientData blankClient = {0, "", "", 0.0}; // blank client
    unsigned int accountNum;                         // account number

    if (!readUintInRange("Enter account number to delete (1 - 100): ", &accountNum, 1, MAX_RECORDS))
    {
        puts("Invalid account number.");
        return;
    }

    fseek(fPtr, (accountNum - 1) * sizeof(struct clientData), SEEK_SET);
    fread(&client, sizeof(struct clientData), 1, fPtr);

    if (client.acctNum == 0)
    {
        printf("Account %d does not exist.\n", accountNum);
    }
    else
    {
        fseek(fPtr, (accountNum - 1) * sizeof(struct clientData), SEEK_SET);
        fwrite(&blankClient, sizeof(struct clientData), 1, fPtr);
        fflush(fPtr);
        printf("Account %d deleted.\n", accountNum);
    }
} // end function deleteRecord

// create and insert record
void newRecord(FILE *fPtr)
{
    struct clientData client = {0, "", "", 0.0};
    unsigned int accountNum; // account number

    if (!readUintInRange("Enter new account number (1 - 100): ", &accountNum, 1, MAX_RECORDS))
    {
        puts("Invalid account number.");
        return;
    }

    fseek(fPtr, (accountNum - 1) * sizeof(struct clientData), SEEK_SET);
    fread(&client, sizeof(struct clientData), 1, fPtr);

    if (client.acctNum != 0)
    {
        printf("Account #%d already contains information.\n", client.acctNum);
        return;
    }

    printf("Enter lastname, firstname, balance\n? ");
    scanf("%14s %9s %lf", client.lastName, client.firstName, &client.balance);
    flushInput();

    client.acctNum = accountNum;
    fseek(fPtr, (client.acctNum - 1) * sizeof(struct clientData), SEEK_SET);
    fwrite(&client, sizeof(struct clientData), 1, fPtr);
    fflush(fPtr);
    printf("Account %d created.\n", accountNum);
} // end function newRecord

// list all non-empty accounts
void listRecords(FILE *fPtr)
{
    struct clientData client = {0, "", "", 0.0};
    int found = 0;

    rewind(fPtr);
    printf("%-6s%-16s%-11s%10s\n", "Acct", "Last Name", "First Name", "Balance");
    while (fread(&client, sizeof(struct clientData), 1, fPtr) == 1)
    {
        if (client.acctNum != 0)
        {
            printf("%-6d%-16s%-11s%10.2f\n", client.acctNum, client.lastName, client.firstName, client.balance);
            found = 1;
        }
    }

    if (!found)
    {
        puts("No active accounts found.");
    }
} // end function listRecords

// search accounts by last name
void searchLastName(FILE *fPtr)
{
    struct clientData client = {0, "", "", 0.0};
    char lastName[15];
    int found = 0;

    printf("Enter last name to search: ");
    scanf("%14s", lastName);
    flushInput();

    rewind(fPtr);
    printf("%-6s%-16s%-11s%10s\n", "Acct", "Last Name", "First Name", "Balance");
    while (fread(&client, sizeof(struct clientData), 1, fPtr) == 1)
    {
        if (client.acctNum != 0 && strcmp(client.lastName, lastName) == 0)
        {
            printf("%-6d%-16s%-11s%10.2f\n", client.acctNum, client.lastName, client.firstName, client.balance);
            found = 1;
        }
    }

    if (!found)
    {
        printf("No accounts found for last name '%s'.\n", lastName);
    }
} // end function searchLastName

// enable user to input menu choice
unsigned int enterChoice(void)
{
    unsigned int menuChoice; // variable to store user's choice

    printf("%s", "\nEnter your choice\n"
                 "1 - store a formatted text file of accounts called\n"
                 "    \"accounts.txt\" for printing\n"
                 "2 - update an account\n"
                 "3 - add a new account\n"
                 "4 - delete an account\n"
                 "5 - list all accounts\n"
                 "6 - search accounts by last name\n"
                 "7 - end program\n? ");

    if (!readUintInRange("", &menuChoice, 1, 7))
    {
        flushInput();
        return 0;
    }

    return menuChoice;
} // end function enterChoice

int readUintInRange(const char *prompt, unsigned int *value, unsigned int min, unsigned int max)
{
    int result;

    if (prompt && *prompt != '\0')
    {
        printf("%s", prompt);
    }

    result = scanf("%u", value);
    if (result != 1)
    {
        return 0;
    }

    if (*value < min || *value > max)
    {
        return 0;
    }

    return 1;
} // end function readUintInRange

int readDouble(const char *prompt, double *value)
{
    int result;

    if (prompt && *prompt != '\0')
    {
        printf("%s", prompt);
    }

    result = scanf("%lf", value);
    if (result != 1)
    {
        return 0;
    }

    return 1;
} // end function readDouble

void flushInput(void)
{
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF)
        ;
} // end function flushInput
