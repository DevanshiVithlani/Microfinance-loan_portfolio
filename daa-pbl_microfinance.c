/* ===== STEP 0: Setup, data record and road map ===== */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
 
#define MAX_B      100     /* maximum number of borrowers            */
#define MAX_BUDGET 500     /* maximum budget (in thousands of Rs)    */
#define NV         6       /* villages: 0 = branch office, 1 to 5    */
#define INF        999999  /* "infinity" for distances               */
 
/* One borrower = one record */
typedef struct {
    int    id;
    char   name[32];
    int    village_id;
    char   village[24];
    int    loan;       /* loan amount in thousands of Rs */
    double rate;       /* interest rate in %             */
    int    risk;       /* risk score 0-100               */
    int    profit;     /* expected profit in Rs          */
    int    start, end; /* visit time window (24h clock)  */
} Borrower;
 
/* Road map as a table: ROADS[a][b] = km between village a and b (0 = no road) */
int ROADS[NV][NV] = {
    { 0, 12, 20,  0,  0,  0},
    {12,  0,  0,  8, 25,  0},
    {20,  0,  0,  5,  0, 30},
    { 0,  8,  5,  0,  0, 10},
    { 0, 25,  0,  0,  0,  7},
    { 0,  0, 30, 10,  7,  0}
};
 
/* ===== STEP 1: Load the borrowers from the CSV file ===== */
/* Returns how many borrowers were read, or -1 if the file is missing */
int load_csv(char filename[], Borrower b[]) {
    FILE *f = fopen(filename, "r");
    if (f == NULL) {
        printf("Cannot open %s\n", filename);
        return -1;
    }
 
    char line[256];
    int n = 0;
    fgets(line, sizeof(line), f);            /* skip the header line */
 
    while (fgets(line, sizeof(line), f) != NULL && n < MAX_B) {
        Borrower t;
        /* sscanf splits one line at the commas; %[^,] means "read text until a comma" */
        int got = sscanf(line, "%d,%31[^,],%d,%23[^,],%d,%lf,%d,%d,%d,%d",
                         &t.id, t.name, &t.village_id, t.village, &t.loan,
                         &t.rate, &t.risk, &t.profit, &t.start, &t.end);
 
        /* validation: reject bad rows */
        if (got != 10 || t.loan <= 0 || t.risk < 0 || t.risk > 100 ||
            t.village_id < 0 || t.village_id >= NV || t.end <= t.start) {
            printf("Skipped an invalid row: %s", line);
            continue;
        }
        b[n] = t;
        n++;
    }
    fclose(f);
    return n;
}
 
void print_borrowers(Borrower b[], int n) {
    printf("%-5s %-14s %-10s %5s %5s %5s %7s  %s\n",
           "ID", "Name", "Village", "Loan", "Rate", "Risk", "Profit", "Visit");
    for (int i = 0; i < n; i++) {
        printf("%-5d %-14s %-10s %4dk %4.1f%% %5d %7d  %02d:00-%02d:00\n",
               b[i].id, b[i].name, b[i].village, b[i].loan, b[i].rate,
               b[i].risk, b[i].profit, b[i].start, b[i].end);
    }
}
 
/* ===== STEP 2: Merge Sort to organise the borrowers ===== */
/* 'by' tells us what to sort on: 1 = risk, 2 = id, 3 = visit end time */
 
/* returns 1 if x should come before (or tie with) y */
int is_before(Borrower x, Borrower y, int by) {
    if (by == 1) return x.risk <= y.risk;
    if (by == 2) return x.id   <= y.id;
    return x.end <= y.end;
}
 
/* merge two sorted halves a[left..mid] and a[mid+1..right] into one sorted part */
void merge(Borrower a[], int left, int mid, int right, int by) {
    Borrower temp[MAX_B];
    int i = left, j = mid + 1, k = 0;
 
    while (i <= mid && j <= right) {
        if (is_before(a[i], a[j], by)) { temp[k] = a[i]; i++; }
        else                           { temp[k] = a[j]; j++; }
        k++;
    }
    while (i <= mid)   { temp[k] = a[i]; i++; k++; }   /* leftovers of left half  */
    while (j <= right) { temp[k] = a[j]; j++; k++; }   /* leftovers of right half */
 
    for (i = 0; i < k; i++) a[left + i] = temp[i];     /* copy back */
}
 
void merge_sort(Borrower a[], int left, int right, int by) {
    if (left >= right) return;            /* 0 or 1 element: already sorted */
    int mid = (left + right) / 2;
    merge_sort(a, left, mid, by);         /* sort left half  */
    merge_sort(a, mid + 1, right, by);    /* sort right half */
    merge(a, left, mid, right, by);       /* join them       */
}
 
/* ===== STEP 3: Binary Search to find a borrower by ID ===== */
/* The array must already be sorted by id. Returns the position, or -1 */
int binary_search_id(Borrower a[], int n, int id) {
    int low = 0, high = n - 1;
    while (low <= high) {
        int mid = (low + high) / 2;
        if (a[mid].id == id)      return mid;       /* found it     */
        else if (a[mid].id < id)  low = mid + 1;    /* look right   */
        else                      high = mid - 1;   /* look left    */
    }
    return -1;                                       /* not present  */
}
/* ===== STEP 4: 0/1 Knapsack (Dynamic Programming) to pick the loans ===== */
/* weight = loan amount, value = expected profit, capacity = budget      */
/* chosen[i] is set to 1 if borrower i gets a loan. Returns total profit. */
int dp[MAX_B + 1][MAX_BUDGET + 1];
 
int knapsack(Borrower b[], int n, int budget, int max_risk, int chosen[]) {
    if (budget > MAX_BUDGET) budget = MAX_BUDGET;
 
    /* dp[i][w] = best profit using the first i borrowers with budget w */
    for (int i = 0; i <= n; i++) {
        for (int w = 0; w <= budget; w++) {
            if (i == 0 || w == 0) {
                dp[i][w] = 0;
            } else {
                dp[i][w] = dp[i - 1][w];                    /* option 1: skip borrower */
                int loan   = b[i - 1].loan;
                int profit = b[i - 1].profit;
                if (b[i - 1].risk <= max_risk && loan <= w) {
                    int take = dp[i - 1][w - loan] + profit; /* option 2: fund borrower */
                    if (take > dp[i][w]) dp[i][w] = take;
                }
            }
        }
    }
 
    /* walk backwards through the table to find who was chosen */
    int w = budget;
    for (int i = n; i >= 1; i--) {
        if (dp[i][w] != dp[i - 1][w]) {   /* value changed, so borrower i was taken */
            chosen[i - 1] = 1;
            w = w - b[i - 1].loan;
        } else {
            chosen[i - 1] = 0;
        }
    }
    return dp[n][budget];
}
 