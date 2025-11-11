#include <bits/stdc++.h>
using namespace std;

/*
 Converted and cleaned-up C -> C++ version.
 Kept original variable names and comments; removed large commented-out sections and improved readability.
 Now also prints the memory matrix after each operation (GD, PD, H, LR, SR, CR, BT).
*/

char M[300][4]; // Main memory (300 words of 4 bytes)
char R[4];      // General Purpose Register
int IC, SI;     // Instruction Counter, SI for read/write/terminate
char IR[4];     // Current Instruction (4 bytes)
int C;          // Toggle switch
int PTR;
int EM;
int TI, PI;
int pte;

struct PCB // process control block
{
    int JOBID, TTL, TLL, TTC, LLC;
};
struct PCB pcb;

int job_term;
int lastlineend;
int totalinst;
int venu;
char buffer[41];      // Temporary buffer to load data from input file and store it in main memory
FILE *Input, *Output; // File pointers

// Prototypes
int main();
void Load();
void INIT();
void bufferclear();
void INIT_PT(int PTR);
int address_storing(int VA);
void getstoreloc(int pteloc);
void StartExecution();
void ExecuteUserProgram();
int address(int VA);
void Read();
void Write();
void MOS();
void Terminate(int caes);
void Terminatee(int caes1, int caes2);

// --- Added: pretty memory dump helper ---
void printMemory(const string &label)
{
    cout << "\n--- Memory Dump after " << label << " (IC=" << IC << ") ---\n";
    for (int i = 0; i < 300; ++i)
    {
        cout << "M[" << setw(3) << setfill('0') << i << "]: ";
        for (int j = 0; j < 4; ++j)
        {
            char ch = M[i][j] ? M[i][j] : ' ';
            cout << ch;
        }
        cout << '\n';
    }
    cout << flush;
    // restore iostream formatting
    cout << setfill(' ');
}

void bufferclear() // Used to clear the buffer before using it again.
{
    for (int i = 0; i < 41; i++) // buffer is 41 characters long
        buffer[i] = '\0';
}

int random_number() // renamed internally to avoid collision with POSIX random(); call via random_number()
{
    return rand() % 30;
}

/*
 The getstoreloc function chooses a free frame and writes its frame number
 into the page table entry at pteloc (keeps original behavior).
*/
void getstoreloc(int pteloc)
{
    int def;
repeat:
    def = random_number() * 10;
    if (def == PTR)
        goto repeat;

    for (int i = 0; i < 10; i++)
    {
        if (M[PTR + i][0] == '*')
            continue;
        int num = ((M[PTR + i][0] - '0') * 1000 + (M[PTR + i][1] - '0') * 100 +
                   (M[PTR + i][2] - '0') * 10 + (M[PTR + i][3] - '0')) * 10;
        if (num == def)
            goto repeat;
    }

    int val = def / 10;
    M[pteloc][0] = (val / 1000) % 10 + '0';
    M[pteloc][1] = (val / 100) % 10 + '0';
    M[pteloc][2] = (val / 10) % 10 + '0';
    M[pteloc][3] = val % 10 + '0';
}

/*
 Translate a virtual address VA into a real address RA.
 If page table entry is empty ('*') sets PI=3 and returns -1.
*/
int address(int VA)
{
    int RA;
    pte = PTR + (VA / 10);
    if (M[pte][0] == '*')
    {
        PI = 3;
        return -1;
    }
    RA = (((M[pte][0] - '0') * 1000 + (M[pte][1] - '0') * 100 +
           (M[pte][2] - '0') * 10 + (M[pte][3] - '0')) * 10) +
         (VA % 10);
    return RA;
}

/*
 Similar to address(), but if the page table entry is empty it assigns a frame
 using getstoreloc and then returns the real address.
*/
int address_storing(int VA)
{
    int RA;
    pte = PTR + (VA / 10);
    if (M[pte][0] == '*')
    {
        getstoreloc(pte);
    }
    RA = (((M[pte][0] - '0') * 1000 + (M[pte][1] - '0') * 100 +
           (M[pte][2] - '0') * 10 + (M[pte][3] - '0')) * 10) +
         (VA % 10);
    return RA;
}

void Read()
{
    int loc = address(((IR[2] - '0') * 10) + (IR[3] - '0'));
    if (loc == -1)
    {
        MOS();
        if (job_term)
            return;
        loc = address(((IR[2] - '0') * 10) + (IR[3] - '0'));
    }

    bufferclear();
    if (!fgets(buffer, 41, Input)) // read a line into buffer
    {
        // No data
        pcb.TTC -= 1;
        Terminate(1);
        lastlineend = 1;
        return;
    }

    if (strncmp(buffer, "$END", 4) == 0)
    {
        pcb.TTC -= 1;
        Terminate(1);
        lastlineend = 1;
        if (job_term)
            return;
    }

    int k = 0;
    while (k < 41 && buffer[k] != '\0')
    {
        for (int j = 0; j < 4; j++)
        {
            if (buffer[k] == '\n')
            {
                k++;
                if (k >= 41) break;
                continue;
            }
            M[loc][j] = buffer[k];
            k++;
            if (k >= 41) break;
        }
        loc++;
    }
}

void Write()
{
    Output = fopen("output.txt", "a");
    if (Output == NULL)
    {
        printf("Output file not found.\n");
        return;
    }

    int loc = address(((IR[2] - '0') * 10) + (IR[3] - '0'));
    if (loc == -1)
    {
        MOS();
        fclose(Output);
        if (job_term)
            return;
    }

    pcb.LLC += 1;
    if (pcb.TLL < pcb.LLC && TI != 2)
    {
        pcb.LLC -= 1;
        Terminate(2);
        fclose(Output);
        return;
    }

    for (int i = loc; i < loc + 10; i++)
    {
        for (int k = 0; k < 4; k++)
        {
            if (M[i][k] != '\0')
                fprintf(Output, "%c", M[i][k]);
            else
                fprintf(Output, " ");
        }
    }
    fprintf(Output, "\n");
    fclose(Output);
}

void Terminate(int caes)
{
    Output = fopen("output.txt", "a");
    if (Output == NULL)
    {
        printf("Output file not found.\n");
        return;
    }

    fprintf(Output, "JOB ID: %04d\n", pcb.JOBID);
    switch (caes)
    {
    case 0:
        if (venu == 0)
            fprintf(Output, "No Error : Terminate(%d) [With TI = 2]\n", caes);
        else
            fprintf(Output, "No Error : Terminate(%d)\n", caes);
        break;
    case 1:
        fprintf(Output, "Out Of Data Error : Terminate(%d)\n", caes);
        break;
    case 2:
        fprintf(Output, "Line Limit Exceeded Error : Terminate(%d)\n", caes);
        break;
    case 3:
        fprintf(Output, "Time Limit Exceeded Error : Terminate(%d)\n", caes);
        break;
    case 4:
        fprintf(Output, "Operation Code Error : Terminate(%d)\n", caes);
        break;
    case 5:
        fprintf(Output, "Operand Error : Terminate(%d)\n", caes);
        break;
    case 6:
        fprintf(Output, "Invalid Page Fault Error : Terminate(%d)\n", caes);
        break;
    default:
        break;
    }

    // Print IC and IR and counters safely
    fprintf(Output, "IC: %d\n", IC);
    {
        char IRs[5] = {'\0', '\0', '\0', '\0', '\0'};
        for (int i = 0; i < 4; ++i) IRs[i] = IR[i] ? IR[i] : '\0';
        fprintf(Output, "IR: %s\n", IRs);
    }
    fprintf(Output, "TTC: %04d\n", pcb.TTC);
    fprintf(Output, "LLC: %04d\n", pcb.LLC);
    fprintf(Output, "\n");
    fclose(Output);

    job_term = 1;
}

void Terminatee(int caes1, int caes2)
{
    Output = fopen("output.txt", "a");
    if (Output == NULL)
    {
        printf("Output file not found.\n");
        return;
    }
    fprintf(Output, "JOB ID: %04d\n", pcb.JOBID);
    if (caes1 == 3 && caes2 == 4)
    {
        fprintf(Output, "Time Limit Exceeded Error : Terminate(%d)\n", caes1);
        fprintf(Output, "Operation Code Error : Terminate(%d)\n", caes2);
    }
    if (caes1 == 3 && caes2 == 5)
    {
        fprintf(Output, "Time Limit Exceeded Error : Terminate(%d)\n", caes1);
        fprintf(Output, "Operand Error : Terminate(%d)\n", caes2);
    }

    fprintf(Output, "IC: %d\n", IC);
    {
        char IRs[5] = {'\0', '\0', '\0', '\0', '\0'};
        for (int i = 0; i < 4; ++i) IRs[i] = IR[i] ? IR[i] : '\0';
        fprintf(Output, "IR: %s\n", IRs);
    }
    fprintf(Output, "TTC: %04d\n", pcb.TTC);
    fprintf(Output, "LLC: %04d\n", pcb.LLC);
    fprintf(Output, "\n");
    fclose(Output);

    job_term = 1;
}

void MOS()
{
    if (TI == 0 && PI == 1)
    {
        Terminate(4);
    }
    else if (TI == 0 && PI == 2)
    {
        Terminate(5);
    }
    else if (TI == 0 && PI == 3)
    {
        if ((IR[0] == 'G' && IR[1] == 'D') || (IR[0] == 'S' && IR[1] == 'R'))
        {
            getstoreloc(pte);
            PI = 0;
        }
        else
        {
            pcb.TTC -= 1;
            Terminate(6);
        }
    }
    else if (TI == 2 && PI == 1)
    {
        Terminatee(3, 4);
    }
    else if (TI == 2 && PI == 2)
    {
        Terminatee(3, 5);
    }
    else if (TI == 2 && PI == 3)
    {
        Terminate(3);
    }
    else if (TI == 0 && SI == 1)
    {
        Read();
    }
    else if (TI == 0 && SI == 2)
    {
        Write();
    }
    else if (TI == 0 && SI == 3)
    {
        Terminate(0);
    }
    else if (TI == 2 && SI == 1)
    {
        pcb.TTC -= 1;
        Terminate(3);
    }
    else if (TI == 2 && SI == 2)
    {
        Write();
        Terminate(3);
    }
    else if (TI == 2 && SI == 3)
    {
        venu = 0;
        Terminate(0);
    }
}

void ExecuteUserProgram()
{
    while (!job_term)
    {
        int loc = address(IC);
        if (loc == -1)
        {
            MOS();
            if (job_term)
                break;
        }
        if (PI != 0)
        {
            MOS();
            if (job_term)
                break;
        }

        // fetch instruction bytes into IR
        for (int i = 0; i < 4; i++)
            IR[i] = M[loc][i];

        // Validate instruction format
        if (IR[0] != 'H' && !(isdigit(IR[2]) && isdigit(IR[3])))
        {
            PI = 2; // Operand error
            IC++;
            pcb.TTC += 1;
            if (pcb.TTL < pcb.TTC)
            {
                TI = 2;
            }
            pcb.TTC -= 1;
            MOS();
            if (job_term)
                break;
        }

        IC++; // move to next instruction in logical instruction counter

        if (IR[0] == 'G' && IR[1] == 'D') // GD - Get data
        {
            pcb.TTC += 1;
            SI = 1;
            if (pcb.TTL < pcb.TTC)
            {
                TI = 2;
                MOS();
                printMemory("GD (TL exceeded)");
                break;
            }
            MOS();
            if (job_term) break;
            printMemory("GD");
        }
        else if (IR[0] == 'P' && IR[1] == 'D') // PD - Print data
        {
            pcb.TTC += 1;
            SI = 2;
            if (pcb.TTL < pcb.TTC)
            {
                TI = 2;
                MOS();
                printMemory("PD (TL exceeded)");
                break;
            }
            MOS();
            if (job_term) break;
            printMemory("PD");
        }
        else if (IR[0] == 'H') // H - Halt
        {
            pcb.TTC += 1;
            if (pcb.TTL < pcb.TTC)
            {
                TI = 2;
            }
            SI = 3;
            MOS();
            printMemory("H");
            break;
        }
        else if (IR[0] == 'L' && IR[1] == 'R') // LR - Load Register
        {
            pcb.TTC += 1;
            if (pcb.TTL < pcb.TTC)
            {
                SI = 1;
                TI = 2;
                MOS();
                printMemory("LR (TL exceeded)");
                break;
            }
            int loc2 = address(((IR[2] - '0') * 10) + (IR[3] - '0'));
            if (loc2 == -1)
            {
                MOS();
                if (job_term) break;
            }
            for (int i = 0; i < 4; i++)
                R[i] = M[loc2][i];

            printMemory("LR");
        }
        else if (IR[0] == 'S' && IR[1] == 'R') // SR - Store Register
        {
            pcb.TTC += 1;
            if (pcb.TTL < pcb.TTC)
            {
                SI = 1;
                TI = 2;
                MOS();
                printMemory("SR (TL exceeded)");
                break;
            }
            int loc2 = address(((IR[2] - '0') * 10) + (IR[3] - '0'));
            if (loc2 == -1)
            {
                MOS();
                if (job_term) break;
                loc2 = address(((IR[2] - '0') * 10) + (IR[3] - '0'));
            }
            for (int i = 0; i < 4; i++)
                M[loc2][i] = R[i];

            printMemory("SR");
        }
        else if (IR[0] == 'C' && IR[1] == 'R') // CR - Compare
        {
            pcb.TTC += 1;
            if (pcb.TTL < pcb.TTC)
            {
                SI = 1;
                TI = 2;
                MOS();
                printMemory("CR (TL exceeded)");
                break;
            }
            int loc2 = address(((IR[2] - '0') * 10) + (IR[3] - '0'));
            if (loc2 == -1)
            {
                MOS();
                if (job_term) break;
            }
            C = 1;
            for (int i = 0; i < 4; i++)
            {
                if (M[loc2][i] != R[i])
                {
                    C = 0;
                    break;
                }
            }

            printMemory("CR");
        }
        else if (IR[0] == 'B' && IR[1] == 'T') // BT - Branch
        {
            pcb.TTC += 1;
            if (pcb.TTL < pcb.TTC)
            {
                SI = 1;
                TI = 2;
                MOS();
                printMemory("BT (TL exceeded)");
                break;
            }
            if (C)
            {
                int loc2 = ((IR[2] - '0') * 10) + (IR[3] - '0');
                IC = loc2;
            }

            printMemory("BT");
        }
        else
        {
            SI = 0;
            PI = 1;
            pcb.TTC += 1;
            if (pcb.TTL < pcb.TTC)
            {
                TI = 2;
            }
            pcb.TTC -= 1;
            MOS();
            if (job_term) break;
            printMemory("INVALID OP");
        }

        if (pcb.TTL < pcb.TTC)
        {
            TI = 2;
            MOS();
            if (job_term) break;
            printMemory("TIME LIMIT");
        }
    }
}

void StartExecution()
{
    IC = 0;
    ExecuteUserProgram();
}

void INIT()
{
    // Initialize memory to '\0'
    for (int i = 0; i < 300; i++)
        for (int j = 0; j < 4; j++)
            M[i][j] = '\0';

    // Initialize registers and arrays
    for (int i = 0; i < 4; i++)
    {
        R[i] = ' ';
        IR[i] = ' ';
    }

    IC = 0;
    SI = 3;
    C = 0;
    TI = 0;
    PI = 0;
    EM = 0;
    PTR = 0;

    char temp1[5], temp2[5], temp3[5];
    for (int l = 0; l < 4; l++)
    {
        temp1[l] = buffer[l + 4];
        temp2[l] = buffer[l + 8];
        temp3[l] = buffer[l + 12];
    }
    temp1[4] = '\0';
    temp2[4] = '\0';
    temp3[4] = '\0';

    pcb.JOBID = atoi(temp1);
    pcb.TTL = atoi(temp2);
    pcb.TLL = atoi(temp3);
    pcb.LLC = 0;
    pcb.TTC = 0;
    job_term = 0;
    lastlineend = 0;
    totalinst = 0;
    bufferclear();
    venu = 1;
}

void INIT_PT(int PTR)
{
    for (int i = PTR; i < (PTR + 10); i++)
        for (int j = 0; j < 4; j++)
            M[i][j] = '*';
}

void Load()
{
    if (Input == NULL)
    {
        printf("Empty File\n");
        return;
    }

    int job = 0; // indicates whether a job is in progress

    while (fgets(buffer, 41, Input) != NULL)
    {
        if (strncmp(buffer, "$AMJ", 4) == 0)
        {
            if (job)
            {
                // previous job would be terminated in original code
            }
            INIT();
            PTR = random_number() * 10;
            INIT_PT(PTR);
            job = 1;
        }
        else if (strncmp(buffer, "$DTA", 4) == 0)
        {
            if (!job)
            {
                printf("DTA found before AMJ\n");
                return;
            }
            bufferclear();
            StartExecution();
            if (lastlineend != 0)
            {
                job = 0;
            }
        }
        else if (strncmp(buffer, "$END", 4) == 0)
        {
            if (!job)
            {
                printf("END found before AMJ\n");
                return;
            }
            job = 0;
        }
        else if (job_term != 1)
        {
            int i = address_storing(IC); // current instruction position
            int j = 0;
            while (j < 41 && buffer[j] != '\0' && buffer[j] != '\n')
            {
                for (int k = 0; k < 4; k++)
                {
                    if (buffer[j] == 'H' && buffer[j] != '\n')
                    {
                        M[i][k] = 'H';
                        j++;
                        break;
                    }
                    M[i][k] = buffer[j++];
                }
                i++;
                IC++;
            }
            totalinst = IC;
        }
        bufferclear();
    }

    if (job)
    {
        Terminate(0);
    }
}

int main()
{
    srand((unsigned)time(nullptr));
    Input = fopen("input.txt", "r");
    Output = fopen("output.txt", "w");

    if (Input == NULL)
    {
        printf("File Not Found\n");
        return 1;
    }
    else
    {
        printf("Input file opened successfully\n");
    }

    Load();

    if (Input) fclose(Input);
    if (Output) fclose(Output);

    return 0;
}
