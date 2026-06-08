#include <gtk/gtk.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <ctype.h>
#include <stdbool.h>
#include <time.h>
#include <unistd.h>

// process management functions 
void on_process_management_click(GtkWidget *widget, gpointer data);
void on_cpu_scheduling_click(GtkWidget *widget, gpointer data);
void on_memory_management_click(GtkWidget *widget, gpointer data);
void on_deadlock_handling_click(GtkWidget *widget, gpointer data);
void on_system_logs_click(GtkWidget *widget, gpointer data);
void on_exit_click(GtkWidget *widget, gpointer data);
void onCreateProcess(GtkWidget *widget, gpointer data);
void onSuspendProcess(GtkWidget *widget, gpointer data);
void onResumeProcess(GtkWidget *widget, gpointer data);
void onTerminateProcess(GtkWidget *widget, gpointer data);

// memory manegement functions 
void show_memory_management_screen();
void show_allocate_memory_dialog();
void show_deallocate_memory_dialog();
void show_fragmentation_report();
void refresh_memory_table_display();
void clear_memory_table();

// scheduling functions 
void show_cpu_scheduling_screen();
void run_fcfs_scheduling();
void run_priority_scheduling();
void refresh_ready_processes_display(GtkWidget *treeview);
int get_ready_process_count();

// deadlock functions 
void show_deadlock_management_screen();
void show_request_resources_dialog();
void show_release_resources_dialog();
void check_safety_state();
void refresh_resource_table_display();
void refresh_allocation_table_display();
void on_pid_combo_changed(GtkComboBox *combo, gpointer user_data);
void check_and_update_process_state(int pid);

system log functions 
void show_system_logs_screen();
void refresh_log_display(GtkWidget *widget, gpointer data);
void clear_log_file();
void export_log_file();
void search_logs(GtkWidget *widget, gpointer data);
void on_export_confirm(GtkWidget *widget, gpointer data);
void log_event_to_file(const char *event);

// helper functions 
int get_process_index(int pid);
int get_process_name(int pid, char *name, int name_size);
int find_process_state(int pid, char *state, int state_size);
void update_process_state_in_table(int pid, const char *new_state);
int is_process_allocated(int pid);
int get_task_type(const char *name);
bool is_valid_integer(const char *str);

// gui presentations and button functions 
void reset_all_buttons();
void set_active_button(GtkWidget *button);
void show_welcome_screen();
void show_process_management_screen();
void show_create_process_dialog();
void show_error_dialog(const char *error_message, ...);
void show_info_dialog(const char *message, ...);
void show_suspend_process_dialog();
void show_resume_process_dialog();
void show_terminate_process_dialog();
void remove_process_from_table(int pid);
void remove_process_completely(int pid);

// Structs / Constants
typedef struct { 
    int pid; 
    char name[30]; 
    int burstTime, 
        arrivalTime, 
        waitingTime, 
        turnaroundTime, 
        priority; 
} SchedulingResult;

typedef struct { 
    GtkWidget *max_entries[5]; 
    GtkWidget *req_entries[5]; 
} ResourceEntries;

typedef struct { 
    GtkWidget *entry; 
    GtkWidget *dialog; 
} ExportDialogData;

typedef struct { 
    int block_id, 
        total_size, 
        free_size; 
        char status[10]; 
        int occupied_by_pid; 
} MemoryBlock;

#define MAX_PROCESSES 10
#define NUM_RESOURCES 5
#define LOG_FILE "serc_log.txt"
#define SCHEDULING_SPEED_MS 500

// Global memory data
MemoryBlock memory_blocks[] = {
    {0, 100, 100, "FREE", -1},
    {1, 150, 150, "FREE", -1},
    {2, 200, 200, "FREE", -1},
    {3, 50, 50, "FREE", -1},
    {4, 250, 250, "FREE", -1},
    {5, 75, 75, "FREE", -1},
    {6, 100, 100, "FREE", -1},
    {7, 99, 99, "FREE", -1}
};
int memory_block_count = 8;
int total_memory = 1024;

// Deadlock resource data
char *resource_names[] = {"Ambulances","Medical Kits","Police Cars","Radio Channels","Fire Trucks"};
int total_resources[]     = {5, 5, 4, 6, 4};
int available_resources[] = {5, 5, 4, 6, 4};
int maximum_resources[MAX_PROCESSES][NUM_RESOURCES];
int allocation_resources[MAX_PROCESSES][NUM_RESOURCES];
int need_resources[MAX_PROCESSES][NUM_RESOURCES];

// Scheduler results storage
SchedulingResult fcfs_results[MAX_PROCESSES];
SchedulingResult priority_results[MAX_PROCESSES];
int fcfs_result_count = 0;
int priority_result_count = 0;

// Global widgets
GtkWidget *main_window = NULL;
GtkWidget *menu_buttons[6];
GtkWidget *content_area = NULL;
GtkWidget *process_table_view = NULL;
GtkWidget *current_screen = NULL;
GtkListStore *process_list_store = NULL;
int next_pid = 101;

GtkWidget *memory_table_view = NULL;
GtkListStore *memory_list_store = NULL;

GtkWidget *resource_table_view = NULL;
GtkWidget *allocation_table_view = NULL;
GtkListStore *resource_list_store = NULL;
GtkListStore *allocation_list_store = NULL;

GtkWidget *log_textview = NULL;
GtkWidget *search_entry = NULL;
GtkWidget *ready_processes_treeview = NULL;
GtkWidget *results_textview = NULL;
GtkListStore *ready_list_store = NULL;
GtkTextBuffer *results_buffer = NULL;

GtkWidget *create_dialog = NULL;
GtkWidget *task_combo = NULL;
GtkWidget *priority_combo = NULL;
GtkWidget *burst_entry = NULL;
GtkWidget *memory_entry = NULL;

// ============ HELPER FUNCTIONS ============

bool is_valid_integer(const char *str) {
    if (!str || !strlen(str)) return false;
    for (int i = 0; str[i]; i++){
        if (!isdigit(str[i])) return false;
    }
    return true;
}

void log_event_to_file(const char *event) {
    FILE *f = fopen(LOG_FILE, "a");
    if (!f) return;
    time_t now = time(NULL); struct tm *t = localtime(&now);
    char ts[30]; strftime(ts, sizeof(ts), "%Y-%m-%d %H:%M:%S", t);
    fprintf(f, "[%s] %s\n", ts, event);
    fclose(f);
}

void show_error_dialog(const char *fmt, ...) {
    va_list a; va_start(a, fmt);
    char buf[512]; vsnprintf(buf, sizeof(buf), fmt, a); va_end(a);
    GtkWidget *d = gtk_message_dialog_new(GTK_WINDOW(main_window), GTK_DIALOG_MODAL|GTK_DIALOG_DESTROY_WITH_PARENT, GTK_MESSAGE_ERROR, GTK_BUTTONS_OK, "%s", buf);
    gtk_window_set_title(GTK_WINDOW(d), "Error");
    gtk_dialog_run(GTK_DIALOG(d)); gtk_widget_destroy(d);
}

void show_info_dialog(const char *fmt, ...) {
    va_list a; va_start(a, fmt);
    char buf[512]; vsnprintf(buf, sizeof(buf), fmt, a); va_end(a);
    GtkWidget *d = gtk_message_dialog_new(GTK_WINDOW(main_window), GTK_DIALOG_MODAL|GTK_DIALOG_DESTROY_WITH_PARENT, GTK_MESSAGE_INFO, GTK_BUTTONS_OK, "%s", buf);
    gtk_window_set_title(GTK_WINDOW(d), "Information");
    gtk_dialog_run(GTK_DIALOG(d)); gtk_widget_destroy(d);
}

void update_process_state_in_table(int pid, const char *new_state) {
    if (!process_list_store) return;
    GtkTreeIter iter; gboolean valid = gtk_tree_model_get_iter_first(GTK_TREE_MODEL(process_list_store), &iter);
    while (valid) {
        int cur; gtk_tree_model_get(GTK_TREE_MODEL(process_list_store), &iter, 0, &cur, -1);
        if (cur == pid) { 
            gtk_list_store_set(process_list_store, &iter, 2, new_state, -1); 
            break; 
        }
        valid = gtk_tree_model_iter_next(GTK_TREE_MODEL(process_list_store), &iter);
    }
}

void remove_process_from_table(int pid) {
    if (!process_list_store) return;
    GtkTreeIter iter; gboolean valid = gtk_tree_model_get_iter_first(GTK_TREE_MODEL(process_list_store), &iter);
    while (valid) {
        int cur; gtk_tree_model_get(GTK_TREE_MODEL(process_list_store), &iter, 0, &cur, -1);
        if (cur == pid) { 
            gtk_list_store_remove(process_list_store, &iter); 
            break; 
        }
        valid = gtk_tree_model_iter_next(GTK_TREE_MODEL(process_list_store), &iter);
    }
}

int get_process_name(int pid, char *name, int sz) {
    if (!process_list_store) return 0;
    GtkTreeIter iter; gboolean valid = gtk_tree_model_get_iter_first(GTK_TREE_MODEL(process_list_store), &iter);
    while (valid) {
        int cur; gchar *n = NULL;
        gtk_tree_model_get(GTK_TREE_MODEL(process_list_store), &iter, 0, &cur, 1, &n, -1);
        if (cur == pid && n) { 
            strncpy(name, n, sz-1); 
            name[sz-1]='\0'; 
            g_free(n); 
            return 1; 
        }
        if (n) g_free(n);
        valid = gtk_tree_model_iter_next(GTK_TREE_MODEL(process_list_store), &iter);
    }
    return 0;
}

int get_process_memory_requirement(int pid) {
    if (!process_list_store) return 0;
    GtkTreeIter iter; gboolean valid = gtk_tree_model_get_iter_first(GTK_TREE_MODEL(process_list_store), &iter);
    while (valid) {
        int cur, mem; gtk_tree_model_get(GTK_TREE_MODEL(process_list_store), &iter, 0, &cur, 4, &mem, -1);
        if (cur == pid) return mem;
        valid = gtk_tree_model_iter_next(GTK_TREE_MODEL(process_list_store), &iter);
    }
    return 0;
}

void add_process_to_table(int pid, const char *name, const char *state, int priority, int burstTime) {
    if (!process_list_store) return;
    GtkTreeIter iter; gtk_list_store_append(process_list_store, &iter);
    gtk_list_store_set(process_list_store, &iter, 0,pid, 1,name, 2,state, 3,priority, 4,burstTime, -1);
    if (ready_processes_treeview && gtk_widget_get_visible(ready_processes_treeview))
        refresh_ready_processes_display(ready_processes_treeview);
}

int get_process_index(int pid) {
    if (!process_list_store) return -1;
    GtkTreeIter iter; gboolean valid = gtk_tree_model_get_iter_first(GTK_TREE_MODEL(process_list_store), &iter);
    int idx = 0;
    while (valid) {
        int cur; gtk_tree_model_get(GTK_TREE_MODEL(process_list_store), &iter, 0, &cur, -1);
        if (cur == pid) return idx;
        idx++; valid = gtk_tree_model_iter_next(GTK_TREE_MODEL(process_list_store), &iter);
    }
    return -1;
}

int get_task_type(const char *name) {
    char low[30]; strncpy(low, name, 29); low[29] = '\0';
    for (int i = 0; low[i]; i++) low[i] = tolower(low[i]);
    if (strstr(low,"ambulance")) return 0;
    if (strstr(low,"police"))    return 1;
    if (strstr(low,"fire"))      return 2;
    return -1;
}

int find_process_state(int pid, char *state, int sz) {
    if (!process_list_store) return 0;
    GtkTreeIter iter; gboolean valid = gtk_tree_model_get_iter_first(GTK_TREE_MODEL(process_list_store), &iter);
    while (valid) {
        int cur; gchar *s = NULL;
        gtk_tree_model_get(GTK_TREE_MODEL(process_list_store), &iter, 0,&cur, 2,&s, -1);
        if (cur == pid && s) { 
            strncpy(state, s, sz-1); 
            state[sz-1]='\0'; 
            g_free(s); 
            return 1; 
        }
        if (s) g_free(s);
        valid = gtk_tree_model_iter_next(GTK_TREE_MODEL(process_list_store), &iter);
    }
    return 0;
}

int is_process_allocated(int pid) {
    for (int i = 0; i < memory_block_count; i++)
        if (memory_blocks[i].occupied_by_pid == pid) return 1;
    return 0;
}

int has_all_resources_allocated(int pid) {
    int idx = get_process_index(pid);
    if (idx == -1 || !is_process_allocated(pid)) return 0;
    for (int i = 0; i < NUM_RESOURCES; i++) {
        if (allocation_resources[idx][i] > 0) 
        return 1;
    }
    return 0;
}

void check_and_update_process_state(int pid) {
    char state[20];
    if (!find_process_state(pid, state, sizeof(state)) || strcmp(state,"NEW") != 0) return;
    if (has_all_resources_allocated(pid)) {
        update_process_state_in_table(pid, "READY");
        char e[100]; sprintf(e, "Process %d changed state from NEW to READY", pid);
        log_event_to_file(e);
        if (ready_processes_treeview && gtk_widget_get_visible(ready_processes_treeview))
            refresh_ready_processes_display(ready_processes_treeview);
    }
}

// ============ PROCESS REMOVAL ============

void remove_process_completely(int pid) {
    int idx = get_process_index(pid);
    for (int i = 0; i < memory_block_count; i++) {
        if (memory_blocks[i].occupied_by_pid == pid) {
            memory_blocks[i].free_size = memory_blocks[i].total_size;
            strcpy(memory_blocks[i].status, "FREE");
            memory_blocks[i].occupied_by_pid = -1;
        }
    }
    if (idx != -1) {
        for (int i = 0; i < NUM_RESOURCES; i++) {
            if (allocation_resources[idx][i] > 0) available_resources[i] += allocation_resources[idx][i];
            allocation_resources[idx][i] = maximum_resources[idx][i] = need_resources[idx][i] = 0;
        }
    }
    remove_process_from_table(pid);
    refresh_memory_table_display();
    refresh_resource_table_display();
    refresh_allocation_table_display();
    if (ready_processes_treeview && gtk_widget_get_visible(ready_processes_treeview))
        refresh_ready_processes_display(ready_processes_treeview);
}

// ============ CPU SCHEDULING ============

int get_ready_process_count() {
    if (!process_list_store) return 0;
    int count = 0;
    GtkTreeIter iter; gboolean valid = gtk_tree_model_get_iter_first(GTK_TREE_MODEL(process_list_store), &iter);
    while (valid) {
        gchar *s = NULL; gtk_tree_model_get(GTK_TREE_MODEL(process_list_store), &iter, 2, &s, -1);
        if (s && strcmp(s,"READY") == 0) count++;
        if (s) g_free(s);
        valid = gtk_tree_model_iter_next(GTK_TREE_MODEL(process_list_store), &iter);
    }
    return count;
}

void refresh_ready_processes_display(GtkWidget *treeview) {
    if (!ready_list_store) {
        ready_list_store = gtk_list_store_new(5, G_TYPE_INT, G_TYPE_STRING, G_TYPE_INT, G_TYPE_INT, G_TYPE_INT);
        gtk_tree_view_set_model(GTK_TREE_VIEW(treeview), GTK_TREE_MODEL(ready_list_store));
    }
    gtk_list_store_clear(ready_list_store);
    if (!process_list_store) return;
    GtkTreeIter iter; gboolean valid = gtk_tree_model_get_iter_first(GTK_TREE_MODEL(process_list_store), &iter);
    while (valid) {
        int pid, priority, burst; gchar *name=NULL, *state=NULL;
        gtk_tree_model_get(GTK_TREE_MODEL(process_list_store), &iter, 0,&pid,1,&name,2,&state,3,&priority,4,&burst,-1);
        if (state && strcmp(state,"READY")==0 && name) {
            int mem = 0;
            for (int i = 0; i < memory_block_count; i++)
                if (memory_blocks[i].occupied_by_pid == pid) { 
                    mem = memory_blocks[i].total_size - memory_blocks[i].free_size; 
                    break; 
                }
            if (mem <= 0) mem = 50;
            GtkTreeIter row; gtk_list_store_append(ready_list_store, &row);
            gtk_list_store_set(ready_list_store, &row, 0,pid, 1,name, 2,priority, 3,burst, 4,mem, -1);
        }
        if (name) g_free(name); 
        if (state) g_free(state);
        valid = gtk_tree_model_iter_next(GTK_TREE_MODEL(process_list_store), &iter);
    }
}

void process_pending_events() { 
    while {
        (gtk_events_pending()) 
        gtk_main_iteration(); 
    }
}

void simulate_process_execution_inline(int pid, const char *name, int burst_time, GtkTextView *log_view) {
    GtkTextBuffer *buf = gtk_text_view_get_buffer(log_view);
    GtkTextIter iter; gtk_text_buffer_get_end_iter(buf, &iter);
    gtk_text_buffer_insert(buf, &iter, "\n", -1);
    gtk_text_buffer_get_end_iter(buf, &iter);
    GtkTextMark *mark = gtk_text_buffer_create_mark(buf, NULL, &iter, TRUE);
    for (int e = 1; e <= burst_time; e++) {
        char msg[200]; 
        snprintf(msg, sizeof(msg), "[CPU] Executing PID %d (%s): %d/%d ms", pid, name, e, burst_time);
        gtk_text_buffer_get_iter_at_mark(buf, &iter, mark);
        GtkTextIter end = iter; 
        gtk_text_iter_forward_to_line_end(&end);
        gtk_text_buffer_delete(buf, &iter, &end);
        gtk_text_buffer_insert(buf, &iter, msg, -1);
        process_pending_events(); 
        usleep(SCHEDULING_SPEED_MS * 1000);
    }
    gtk_text_buffer_delete_mark(buf, mark);
    gtk_text_buffer_get_end_iter(buf, &iter);
    gtk_text_buffer_insert(buf, &iter, "\n", -1);
}

// Generic scheduling runner used by both FCFS and Priority
typedef struct { 
    int pid; 
    char name[30]; 
    int burstTime, 
        arrivalTime, 
        priority; 
} ReadyProcess;

static void run_scheduling(const char *algo_title, const char *results_title, int show_priority, SchedulingResult *results) {
    int ready_count = get_ready_process_count();
    if (ready_count == 0) {
        show_error_dialog("No READY processes available for scheduling.\nPlease create processes and allocate memory/resources to make them READY.");
        return;
    }
    char log_msg[100]; snprintf(log_msg, sizeof(log_msg), "%s Scheduling started", algo_title);
    log_event_to_file(log_msg);

    ReadyProcess rp[MAX_PROCESSES]; int count = 0;
    GtkTreeIter iter; gboolean valid = gtk_tree_model_get_iter_first(GTK_TREE_MODEL(process_list_store), &iter);
    while (valid && count < MAX_PROCESSES) {
        gchar *name=NULL, *state=NULL;
        gtk_tree_model_get(GTK_TREE_MODEL(process_list_store), &iter, 0, &rp[count].pid, 1, &name, 2, &state, 3, &rp[count].priority, 4, &rp[count].burstTime, -1);
        if (state && strcmp(state,"READY")==0 && name) {
            strncpy(rp[count].name, name, 29); 
            rp[count].name[29]='\0';
            rp[count].arrivalTime = count; count++;
        }
        if (name) g_free(name); 
        if (state) g_free(state);
        valid = gtk_tree_model_iter_next(GTK_TREE_MODEL(process_list_store), &iter);
    }

    // Sort: FCFS by arrivalTime, Priority by priority value
    for (int i = 0; i < count-1; i++)
        for (int j = 0; j < count-i-1; j++) {
            int cond = show_priority ? (rp[j].priority > rp[j+1].priority) : (rp[j].arrivalTime > rp[j+1].arrivalTime);
            if (cond) { 
                ReadyProcess tmp = rp[j]; 
                rp[j] = rp[j+1]; 
                rp[j+1] = tmp; 
            }
        }

    GtkTextView *log_view = (results_textview && GTK_IS_TEXT_VIEW(results_textview)) ? GTK_TEXT_VIEW(results_textview) : NULL;
    if (results_buffer) gtk_text_buffer_set_text(results_buffer, "", -1);

    GtkTextIter ri;
    if (results_buffer) {
        gtk_text_buffer_get_end_iter(results_buffer, &ri);
        char hdr[500]; snprintf(hdr, sizeof(hdr),
            "================================================================================\n"
            "                   %s - EXECUTION SEQUENCE\n"
            "================================================================================\n\n", algo_title);
        gtk_text_buffer_insert(results_buffer, &ri, hdr, -1);
    }

    int cur_time = 0; float total_w = 0, total_t = 0;
    for (int i = 0; i < count; i++) {
        process_pending_events();
        if (log_view) {
            GtkTextBuffer *b = gtk_text_view_get_buffer(log_view); GtkTextIter it;
            char msg[200];
            if (show_priority) {
                snprintf(msg, sizeof(msg), ">>> Starting PID %d (%s) (Priority: %d, Burst: %d ms) <<<", rp[i].pid, rp[i].name, rp[i].priority, rp[i].burstTime);
            } else {
                snprintf(msg, sizeof(msg), ">>> Starting PID %d (%s) (Burst: %d ms) <<<", rp[i].pid, rp[i].name, rp[i].burstTime);
            }
            gtk_text_buffer_get_end_iter(b,&it); gtk_text_buffer_insert(b,&it,msg,-1);
            gtk_text_buffer_get_end_iter(b,&it); gtk_text_buffer_insert(b,&it,"\n",-1);
            process_pending_events();
            simulate_process_execution_inline(rp[i].pid, rp[i].name, rp[i].burstTime, log_view);
        } else { 
            usleep(rp[i].burstTime * SCHEDULING_SPEED_MS * 1000); 
        }

        int wt = cur_time - rp[i].arrivalTime; if (wt < 0) wt = 0;
        int tt = wt + rp[i].burstTime;
        results[i].pid = rp[i].pid; strncpy(results[i].name, rp[i].name, 29);
        results[i].burstTime = rp[i].burstTime; 
        results[i].waitingTime = wt; 
        results[i].turnaroundTime = tt;
        total_w += wt; 
        total_t += tt;

        if (log_view) {
            GtkTextBuffer *b = gtk_text_view_get_buffer(log_view); GtkTextIter it;
            char msg[150]; snprintf(msg, sizeof(msg), ">>> PID %d (%s) Completed - Wait: %d ms, Turnaround: %d ms <<<", rp[i].pid, rp[i].name, wt, tt);
            gtk_text_buffer_get_end_iter(b,&it); gtk_text_buffer_insert(b,&it,msg,-1);
            gtk_text_buffer_get_end_iter(b,&it); gtk_text_buffer_insert(b,&it,"\n\n",-1);
            process_pending_events();
        }
        cur_time += rp[i].burstTime;
        char le[200];
        if (show_priority) {
            sprintf(le, "%s: Process %d (%s) (Priority %d) completed - Wait: %d ms, Turnaround: %d ms", algo_title, rp[i].pid, rp[i].name, rp[i].priority, wt, tt);
        } else {
            sprintf(le, "%s: Process %d (%s) completed - Wait: %d ms, Turnaround: %d ms", algo_title, rp[i].pid, rp[i].name, wt, tt);
        }
        log_event_to_file(le);
        remove_process_completely(rp[i].pid); 
        process_pending_events();
    }

    refresh_memory_table_display(); 
    refresh_resource_table_display();
    refresh_allocation_table_display(); 
    refresh_ready_processes_display(ready_processes_treeview);

    float avg_w = count > 0 ? total_w / count : 0, avg_t = count > 0 ? total_t / count : 0;

    if (results_buffer) {
        gtk_text_buffer_get_end_iter(results_buffer, &ri);
        char hdr[500];
        if (show_priority) {
            snprintf(hdr, sizeof(hdr),
                "\n\n================================================================================\n"
                "                      %s RESULTS\n"
                "================================================================================\n\n"
                "PID     Name                    Priority   Burst(ms)   Wait(ms)    Turnaround(ms)\n"
                "------- ----------------------- ---------- ----------- ----------- --------------\n", results_title);
        } else {
            snprintf(hdr, sizeof(hdr),
                "\n\n================================================================================\n"
                "                         %s RESULTS\n"
                "================================================================================\n\n"
                "PID     Name                    Burst(ms)   Wait(ms)    Turnaround(ms)\n"
                "------- ----------------------- ----------- ----------- --------------\n", results_title);
        }
        gtk_text_buffer_insert(results_buffer, &ri, hdr, -1);

        for (int i = 0; i < count; i++) {
            char line[150];
            if (show_priority) {
                snprintf(line, sizeof(line), "%-7d %-23s %-10d %-11d %-11d %d\n", results[i].pid, results[i].name, rp[i].priority, results[i].burstTime, results[i].waitingTime, results[i].turnaroundTime);
            } else {
                snprintf(line, sizeof(line), "%-7d %-23s %-11d %-11d %d\n", results[i].pid, results[i].name, results[i].burstTime, results[i].waitingTime, results[i].turnaroundTime);
            }
            gtk_text_buffer_insert(results_buffer, &ri, line, -1);
        }
        char sum[300]; snprintf(sum, sizeof(sum),
            "\n================================================================================\n"
            "Average Waiting Time: %.2f ms\nAverage Turnaround Time: %.2f ms\nCPU Utilization: 100.00%%\n"
            "================================================================================\n", avg_w, avg_t);
        gtk_text_buffer_insert(results_buffer, &ri, sum, -1);
    }

    char ls[200]; sprintf(ls, "%s Scheduling completed - Avg Wait: %.2f ms, Avg Turnaround: %.2f ms, CPU Util: 100.00%%", algo_title, avg_w, avg_t);
    log_event_to_file(ls);

    if (results_buffer) {
        GtkTextIter end; gtk_text_buffer_get_end_iter(results_buffer, &end);
        gtk_text_view_scroll_to_iter(GTK_TEXT_VIEW(results_textview), &end, 0.0, FALSE, 0, 0);
    }
}

void run_fcfs_scheduling() { 
    run_scheduling("FCFS", "FCFS SCHEDULING", 0, fcfs_results); 
}
void run_priority_scheduling() { 
    run_scheduling("Priority", "PRIORITY SCHEDULING", 1, priority_results); 
}

void show_cpu_scheduling_screen() {
    if (current_screen) gtk_widget_destroy(current_screen);
    current_screen = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_widget_set_hexpand(current_screen, TRUE); gtk_widget_set_vexpand(current_screen, TRUE);
    gtk_container_set_border_width(GTK_CONTAINER(current_screen), 10);

    GtkWidget *title = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(title), "<span size='x-large' weight='bold'> CPU Scheduling </span>");
    gtk_label_set_xalign(GTK_LABEL(title), 0.0);
    gtk_box_pack_start(GTK_BOX(current_screen), title, FALSE, FALSE, 10);

    GtkWidget *ready_frame = gtk_frame_new("READY PROCESSES (Available for Scheduling)");
    gtk_box_pack_start(GTK_BOX(current_screen), ready_frame, FALSE, FALSE, 10);

    GtkWidget *ready_scrolled = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(ready_scrolled), GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_size_request(ready_scrolled, -1, 150);
    gtk_container_add(GTK_CONTAINER(ready_frame), ready_scrolled);

    ready_processes_treeview = gtk_tree_view_new();
    ready_list_store = gtk_list_store_new(5, G_TYPE_INT, G_TYPE_STRING, G_TYPE_INT, G_TYPE_INT, G_TYPE_INT);
    gtk_tree_view_set_model(GTK_TREE_VIEW(ready_processes_treeview), GTK_TREE_MODEL(ready_list_store));

    struct { 
        const char *title; 
        int col; 
        int w; 
    } rcols[] = {
        {"PID", 0, 60},
        {"Name", 1, 200},
        {"Priority", 2, 80},
        {"Burst Time (ms)", 3, 100},
        {"Memory (KB)", 4, 90}
    };
    for (int i = 0; i < 5; i++) {
        GtkCellRenderer *r = gtk_cell_renderer_text_new();
        GtkTreeViewColumn *c = gtk_tree_view_column_new_with_attributes(rcols[i].title, r, "text", rcols[i].col, NULL);
        gtk_tree_view_column_set_min_width(c, rcols[i].w);
        gtk_tree_view_append_column(GTK_TREE_VIEW(ready_processes_treeview), c);
    }
    gtk_container_add(GTK_CONTAINER(ready_scrolled), ready_processes_treeview);

    GtkWidget *btn_frame = gtk_frame_new("SCHEDULING ALGORITHMS");
    gtk_box_pack_start(GTK_BOX(current_screen), btn_frame, FALSE, FALSE, 10);
    GtkWidget *btn_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 20);
    gtk_container_set_border_width(GTK_CONTAINER(btn_box), 15);
    gtk_container_add(GTK_CONTAINER(btn_frame), btn_box);

    GtkWidget *btn_fcfs = gtk_button_new_with_label("Run FCFS Scheduling");
    GtkWidget *btn_pri  = gtk_button_new_with_label("Run Priority Scheduling");
    gtk_widget_set_size_request(btn_fcfs, 200, 45); gtk_widget_set_size_request(btn_pri, 200, 45);
    gtk_box_pack_start(GTK_BOX(btn_box), btn_fcfs, FALSE, FALSE, 5);
    gtk_box_pack_start(GTK_BOX(btn_box), btn_pri,  FALSE, FALSE, 5);

    GtkWidget *res_frame = gtk_frame_new("SCHEDULING RESULTS (Execution Sequence + Results Table)");
    gtk_box_pack_start(GTK_BOX(current_screen), res_frame, TRUE, TRUE, 10);
    GtkWidget *res_scrolled = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(res_scrolled), GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_container_add(GTK_CONTAINER(res_frame), res_scrolled);

    results_textview = gtk_text_view_new();
    results_buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(results_textview));
    gtk_text_view_set_editable(GTK_TEXT_VIEW(results_textview), FALSE);
    gtk_text_view_set_cursor_visible(GTK_TEXT_VIEW(results_textview), FALSE);
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(results_textview), GTK_WRAP_WORD);

    GtkCssProvider *cp = gtk_css_provider_new();
    gtk_css_provider_load_from_data(cp, "textview { 
        font-family: 'Courier New', monospace; 
        font-size: 9pt; 
        background-color: white; 
        color: black; 
    }", -1, NULL);
    gtk_style_context_add_provider(gtk_widget_get_style_context(results_textview), GTK_STYLE_PROVIDER(cp), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    g_object_unref(cp);
    gtk_container_add(GTK_CONTAINER(res_scrolled), results_textview);

    g_signal_connect(btn_fcfs, "clicked", G_CALLBACK(run_fcfs_scheduling), NULL);
    g_signal_connect(btn_pri,  "clicked", G_CALLBACK(run_priority_scheduling), NULL);

    refresh_ready_processes_display(ready_processes_treeview);
    gtk_container_add(GTK_CONTAINER(content_area), current_screen);
    gtk_widget_show_all(content_area);
}

// ============ SYSTEM LOGS ============

void refresh_log_display(GtkWidget *widget, gpointer data) {
    GtkTextView *tv = GTK_IS_TEXT_VIEW(data) ? GTK_TEXT_VIEW(data) : (GTK_IS_TEXT_VIEW(log_textview) ? GTK_TEXT_VIEW(log_textview) : NULL);
    if (!tv) return;
    GtkTextBuffer *buf = gtk_text_view_get_buffer(tv);
    gtk_text_buffer_set_text(buf, "", -1);
    GtkTextIter iter; gtk_text_buffer_get_end_iter(buf, &iter);

    FILE *f = fopen(LOG_FILE, "r");
    if (!f) {
        gtk_text_buffer_insert(buf, &iter,
            "====================================================================================================\n"
            "                                                      NO LOG FILE FOUND\n"
            "====================================================================================================\n"
            "The log file (serc_log.txt) does not exist yet.\nLogs will appear here once you perform actions.\n"
            "====================================================================================================\n", -1);
        return;
    }
    gtk_text_buffer_insert(buf, &iter,
        "===================================================================================================================\n"
        "                                                   SERC MINI-OS SYSTEM LOGS\n"
        "===================================================================================================================\n\n", -1);
    char line[1024]; int lc = 0;
    while (fgets(line, sizeof(line), f)) {
        line[strcspn(line,"\n")] = 0;
        if (strlen(line)) {
            char fl[1024]; 
            snprintf(fl, sizeof(fl), "%s\n", line);
            gtk_text_buffer_get_end_iter(buf, &iter);
            gtk_text_buffer_insert(buf, &iter, fl, -1); 
            lc++;
        }
    }
    fclose(f);
    char foot[256]; snprintf(foot, sizeof(foot),
        "\n===================================================================================================================\nTotal Entries: %d\n"
        "===================================================================================================================\n", lc);
    gtk_text_buffer_get_end_iter(buf, &iter);
    gtk_text_buffer_insert(buf, &iter, foot, -1);
    gtk_text_view_scroll_to_iter(tv, &iter, 0.0, FALSE, 0, 0);
}

void clear_log_file() {
    GtkWidget *d = gtk_message_dialog_new(GTK_WINDOW(main_window), GTK_DIALOG_MODAL|GTK_DIALOG_DESTROY_WITH_PARENT, GTK_MESSAGE_QUESTION, GTK_BUTTONS_YES_NO, "Are you sure you want to clear all system logs?\n\nThis action cannot be undone.");
    gtk_window_set_title(GTK_WINDOW(d), "Confirm Clear Logs");
    int r = gtk_dialog_run(GTK_DIALOG(d)); gtk_widget_destroy(d);
    if (r == GTK_RESPONSE_YES) {
        FILE *f = fopen(LOG_FILE, "w");
        if (f) {
            time_t now = time(NULL); 
            struct tm *t = localtime(&now); 
            char ts[30];
            strftime(ts, sizeof(ts), "%Y-%m-%d %H:%M:%S", t);
            fprintf(f, "[%s] System logs cleared by user\n", ts); 
            fclose(f);
            show_info_dialog("System logs cleared successfully!");
            if (log_textview && GTK_IS_TEXT_VIEW(log_textview)) refresh_log_display(NULL, log_textview);
        } else { 
            show_error_dialog("Could not open log file for clearing."); 
        }
    }
}

void on_export_confirm(GtkWidget *button, gpointer data) {
    ExportDialogData *ed = (ExportDialogData *)data;
    const char *fn = gtk_entry_get_text(GTK_ENTRY(ed -> entry));
    if (!fn || !strlen(fn)) { 
        show_error_dialog("Please enter a valid filename."); 
        return; 
    }
    FILE *src = fopen(LOG_FILE,"r"); 
    if (!src) { 
        show_error_dialog("Could not open source log file."); 
        return; 
    }
    FILE *dst = fopen(fn,"w");
    if (!dst) { 
        show_error_dialog("Could not create export file.");
        fclose(src); 
        return; 
    }
    char ch; 
    while ((ch = fgetc(src)) != EOF) fputc(ch,dst);
    fclose(src); 
    fclose(dst);
    char msg[256]; 
    snprintf(msg, sizeof(msg), "Logs exported successfully to:\n%s", fn);
    show_info_dialog(msg); 
    gtk_widget_destroy(ed -> dialog); 
    g_free(ed);
}

void export_log_file() {
    GtkWidget *dialog = gtk_dialog_new_with_buttons("Export Logs", GTK_WINDOW(main_window), GTK_DIALOG_MODAL|GTK_DIALOG_DESTROY_WITH_PARENT, NULL, 0, NULL, NULL);
    gtk_window_set_default_size(GTK_WINDOW(dialog), 400, 150);
    gtk_window_set_resizable(GTK_WINDOW(dialog), FALSE);

    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(vbox), 15);
    gtk_container_add(GTK_CONTAINER(gtk_dialog_get_content_area(GTK_DIALOG(dialog))), vbox);

    GtkWidget *lbl = gtk_label_new("Enter filename to export logs:");
    gtk_widget_set_halign(lbl, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(vbox), lbl, FALSE, FALSE, 0);

    GtkWidget *entry = gtk_entry_new();
    time_t now = time(NULL); struct tm *t = localtime(&now); char def[100];
    strftime(def, sizeof(def), "serc_log_export_%Y%m%d_%H%M%S.txt", t);
    gtk_entry_set_text(GTK_ENTRY(entry), def);
    gtk_box_pack_start(GTK_BOX(vbox), entry, FALSE, FALSE, 0);

    GtkWidget *bb = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_box_pack_start(GTK_BOX(bb), gtk_label_new(NULL), TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(vbox), bb, FALSE, FALSE, 10);

    GtkWidget *btn_exp = gtk_button_new_with_label("Export");
    GtkWidget *btn_can = gtk_button_new_with_label("Cancel");

    ExportDialogData *ed = g_new(ExportDialogData, 1);
    ed -> entry = entry; 
    ed -> dialog = dialog;
    g_signal_connect(btn_exp, "clicked", G_CALLBACK(on_export_confirm), ed);
    g_signal_connect_swapped(btn_can, "clicked", G_CALLBACK(gtk_widget_destroy), dialog);
    gtk_box_pack_start(GTK_BOX(bb), btn_exp, FALSE, FALSE, 5);
    gtk_box_pack_start(GTK_BOX(bb), btn_can, FALSE, FALSE, 5);
    gtk_widget_show_all(dialog);
}

void search_logs(GtkWidget *widget, gpointer data) {
    GtkTextView *tv = GTK_IS_TEXT_VIEW(data) ? GTK_TEXT_VIEW(data) : (GTK_IS_TEXT_VIEW(log_textview) ? GTK_TEXT_VIEW(log_textview) : NULL);
    if (!tv) return;
    const char *q = gtk_entry_get_text(GTK_ENTRY(search_entry));
    if (!q || !strlen(q)) { 
        refresh_log_display(NULL, tv); 
        return; 
    }
    GtkTextBuffer *buf = gtk_text_view_get_buffer(tv);
    gtk_text_buffer_set_text(buf, "", -1);
    FILE *f = fopen(LOG_FILE, "r"); 
    if (!f) return;
    char line[1024]; 
    int mc = 0; 
    GtkTextIter iter;
    gtk_text_buffer_get_end_iter(buf, &iter);
    char hdr[256]; 
    snprintf(hdr, sizeof(hdr),
        "===================================================================================================================\n"
        "                                              SEARCH RESULTS - \"%s\"\n"
        "===================================================================================================================\n\n", q);
    gtk_text_buffer_insert(buf, &iter, hdr, -1);
    while (fgets(line, sizeof(line), f)) {
        line[strcspn(line,"\n")] = 0;
        if (strlen(line) && strstr(line, q)) {
            char fl[1024]; snprintf(fl, sizeof(fl), "%s\n", line);
            gtk_text_buffer_get_end_iter(buf, &iter);
            gtk_text_buffer_insert(buf, &iter, fl, -1); mc++;
        }
    }
    fclose(f);
    char foot[256]; 
    snprintf(foot, sizeof(foot),
        "\n===================================================================================================================\n"
        "Found %d matching entries\n"
        "===================================================================================================================\n", mc);
    gtk_text_buffer_get_end_iter(buf, &iter);
    gtk_text_buffer_insert(buf, &iter, foot, -1);
}

void show_system_logs_screen() {
    if (current_screen) gtk_widget_destroy(current_screen);
    current_screen = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_widget_set_hexpand(current_screen, TRUE); gtk_widget_set_vexpand(current_screen, TRUE);
    gtk_container_set_border_width(GTK_CONTAINER(current_screen), 10);

    GtkWidget *title = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(title), "<span size='x-large' weight='bold'> System Logs </span>");
    gtk_label_set_xalign(GTK_LABEL(title), 0.0);
    gtk_box_pack_start(GTK_BOX(current_screen), title, FALSE, FALSE, 10);

    GtkWidget *bb = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_box_pack_start(GTK_BOX(current_screen), bb, FALSE, FALSE, 5);

    GtkWidget *btn_ref = gtk_button_new_with_label("Refresh Logs");
    GtkWidget *btn_clr = gtk_button_new_with_label("Clear Logs");
    GtkWidget *btn_exp = gtk_button_new_with_label("Export Logs");
    gtk_widget_set_size_request(btn_ref, 120, 35);
    gtk_widget_set_size_request(btn_clr, 120, 35);
    gtk_widget_set_size_request(btn_exp, 120, 35);
    gtk_box_pack_start(GTK_BOX(bb), btn_ref, FALSE, FALSE, 5);
    gtk_box_pack_start(GTK_BOX(bb), btn_clr, FALSE, FALSE, 5);
    gtk_box_pack_start(GTK_BOX(bb), btn_exp, FALSE, FALSE, 5);

    GtkWidget *sb = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_box_pack_start(GTK_BOX(current_screen), sb, FALSE, FALSE, 10);
    gtk_box_pack_start(GTK_BOX(sb), gtk_label_new("Search:"), FALSE, FALSE, 5);
    search_entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(search_entry), "Enter text to search in logs...");
    gtk_widget_set_size_request(search_entry, 300, -1);
    gtk_box_pack_start(GTK_BOX(sb), search_entry, FALSE, FALSE, 5);
    GtkWidget *btn_srch = gtk_button_new_with_label("Search");
    GtkWidget *btn_rst  = gtk_button_new_with_label("Reset");
    gtk_widget_set_size_request(btn_srch, 80, 30); 
    gtk_widget_set_size_request(btn_rst, 80, 30);
    gtk_box_pack_start(GTK_BOX(sb), btn_srch, FALSE, FALSE, 5);
    gtk_box_pack_start(GTK_BOX(sb), btn_rst,  FALSE, FALSE, 5);
    gtk_box_pack_start(GTK_BOX(sb), gtk_label_new(" "), TRUE, TRUE, 0);

    GtkWidget *status = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(status), "<span size='small' foreground='gray'> Logs are stored in: serc_log.txt </span>");
    gtk_label_set_xalign(GTK_LABEL(status), 0.0);
    gtk_box_pack_start(GTK_BOX(current_screen), status, FALSE, FALSE, 5);

    GtkWidget *sw = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(sw), GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_vexpand(sw, TRUE);
    gtk_box_pack_start(GTK_BOX(current_screen), sw, TRUE, TRUE, 5);

    log_textview = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(log_textview), FALSE);
    gtk_text_view_set_cursor_visible(GTK_TEXT_VIEW(log_textview), FALSE);
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(log_textview), GTK_WRAP_WORD);

    GtkCssProvider *cp = gtk_css_provider_new();
    gtk_css_provider_load_from_data(cp, "textview { 
        font-family: 'Courier New', monospace; 
        font-size: 10pt; 
        background-color: white; 
        color: black; 
    }", -1, NULL);
    gtk_style_context_add_provider(gtk_widget_get_style_context(log_textview), GTK_STYLE_PROVIDER(cp), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    g_object_unref(cp);
    gtk_container_add(GTK_CONTAINER(sw), log_textview);

    g_signal_connect(btn_ref,  "clicked",  G_CALLBACK(refresh_log_display), log_textview);
    g_signal_connect(btn_clr,  "clicked",  G_CALLBACK(clear_log_file), NULL);
    g_signal_connect(btn_exp,  "clicked",  G_CALLBACK(export_log_file), NULL);
    g_signal_connect(btn_srch, "clicked",  G_CALLBACK(search_logs), log_textview);
    g_signal_connect(btn_rst,  "clicked",  G_CALLBACK(refresh_log_display), log_textview);
    g_signal_connect(search_entry, "activate", G_CALLBACK(search_logs), log_textview);

    refresh_log_display(NULL, log_textview);
    gtk_container_add(GTK_CONTAINER(content_area), current_screen);
    gtk_widget_show_all(content_area);
}

// ============ MEMORY MANAGEMENT ============

void refresh_memory_table_display() {
    if (!memory_list_store) return;
    gtk_list_store_clear(memory_list_store);
    for (int i = 0; i < memory_block_count; i++) {
        GtkTreeIter it; gtk_list_store_append(memory_list_store, &it);
        gtk_list_store_set(memory_list_store, &it,
            0,memory_blocks[i].block_id, 1,memory_blocks[i].total_size,
            2,memory_blocks[i].free_size, 3,memory_blocks[i].status,
            4,memory_blocks[i].occupied_by_pid, -1);
    }
}

int first_fit(int req) {
    for (int i = 0; i < memory_block_count; i++)
        if (strcmp(memory_blocks[i].status,"FREE") == 0 && memory_blocks[i].free_size >= req) return i;
    return -1;
}
int best_fit(int req) {
    int bi =- 1;
    int bs = total_memory + 1;
    for (int i = 0; i < memory_block_count; i++)
        if (strcmp(memory_blocks[i].status,"FREE")==0 && memory_blocks[i].free_size>=req && memory_blocks[i].free_size<bs) { 
            bs = memory_blocks[i].free_size; 
            bi = i; 
        }
    return bi;
}

void do_allocate_memory(GtkWidget *widget, gpointer data) {
    GtkWidget *dialog = GTK_WIDGET(data);
    GtkWidget *pc = GTK_WIDGET(g_object_get_data(G_OBJECT(dialog),"pid_combo"));
    GtkWidget *sc = GTK_WIDGET(g_object_get_data(G_OBJECT(dialog),"strategy_combo"));
    const char *pt = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(pc));
    if (!pt) { 
        show_error_dialog("Please select a process"); 
        return; 
    }
    int pid; 
    sscanf(pt,"%d",&pid);
    char name[30];
    if (!get_process_name(pid,name,sizeof(name))) { 
        show_error_dialog("Process with PID %d does not exist", pid); g
        tk_widget_destroy(dialog); 
        return; 
    }
    int mem = get_process_memory_requirement(pid);
    if (mem <= 0) { 
        show_error_dialog("Process has no memory requirement specified", pid); 
        gtk_widget_destroy(dialog); 
        return; 
    }
    const char *st = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(sc));
    int bi = strcmp(st,"First-Fit") == 0 ? first_fit(mem) : best_fit(mem);
    if (bi == -1) { 
        show_error_dialog("No suitable memory block found for %d KB", mem); 
        gtk_widget_destroy(dialog); 
        return; 
    }
    memory_blocks[bi].free_size = memory_blocks[bi].total_size - mem;
    strcpy(memory_blocks[bi].status,"OCCUPIED"); 
    memory_blocks[bi].occupied_by_pid = pid;
    refresh_memory_table_display();
    show_info_dialog("Memory allocated successfully!\n\nProcess: %d (%s)\nBlock: %d\nSize: %d KB", pid, name, bi, mem);
    char le[100]; sprintf(le, "Process %d (%s) allocated Block %d (%d KB) - Strategy: %s", pid, name, bi, mem, st);
    log_event_to_file(le); 
    check_and_update_process_state(pid); 
    gtk_widget_destroy(dialog);
    if (ready_processes_treeview && gtk_widget_get_visible(ready_processes_treeview)) refresh_ready_processes_display(ready_processes_treeview);
}

void do_deallocate_memory(GtkWidget *widget, gpointer data) {
    GtkWidget *dialog = GTK_WIDGET(data);
    GtkWidget *pc = GTK_WIDGET(g_object_get_data(G_OBJECT(dialog),"pid_combo"));
    const char *pt = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(pc));
    if (!pt) { 
        show_error_dialog("Please select a process"); 
        return; 
    }
    int pid; 
    sscanf(pt, "%d", &pid);
    int bi = -1;
    for (int i = 0; i < memory_block_count; i++) {
        if (memory_blocks[i].occupied_by_pid == pid) { 
            bi = i; 
            break; 
        }
    }
    if (bi == -1) { 
        show_error_dialog("Process %d has no memory allocated", pid); 
        gtk_widget_destroy(dialog); 
        return; 
    }
    memory_blocks[bi].free_size = memory_blocks[bi].total_size;
    strcpy(memory_blocks[bi].status, "FREE"); 
    memory_blocks[bi].occupied_by_pid = -1;
    refresh_memory_table_display();
    show_info_dialog("Memory deallocated successfully for Process %d", pid);
    char le[100]; 
    sprintf(le, "Process %d memory deallocated (Block %d freed)", pid, bi);
    log_event_to_file(le); 
    gtk_widget_destroy(dialog);
    if (ready_processes_treeview && gtk_widget_get_visible(ready_processes_treeview)) refresh_ready_processes_display(ready_processes_treeview);
}

void show_fragmentation_report() {
    int tf = 0;
    int iw = 0;
    int fbc = 0;
    int obc = 0;
    for (int i = 0; i < memory_block_count; i++) {
        if (strcmp(memory_blocks[i].status, "OCCUPIED") == 0) { 
            obc++; 
            iw += memory_blocks[i].free_size; 
        } else { 
            fbc++; 
            tf += memory_blocks[i].free_size; 
        }
    }
    char r[512]; 
    snprintf(r, sizeof(r), "Total Blocks: %d\nOccupied Blocks: %d\nFree Blocks: %d\nTotal Free Memory: %d KB\nInternal Fragmentation: %d KB", memory_block_count, obc, fbc, tf, iw);
    show_info_dialog(r);
    char le[200]; 
    sprintf(le, "Fragmentation report: %d KB internal waste, %d KB free", iw, tf);
    log_event_to_file(le);
}

// Generic dialog builder helpers
static GtkWidget *make_dialog(const char *title, int w, int h) {
    GtkWidget *d = gtk_dialog_new_with_buttons(title, GTK_WINDOW(main_window), GTK_DIALOG_MODAL|GTK_DIALOG_DESTROY_WITH_PARENT, NULL, 0, NULL, NULL);
    gtk_window_set_default_size(GTK_WINDOW(d), w, h);
    gtk_window_set_resizable(GTK_WINDOW(d), FALSE);
    return d;
}
static GtkWidget *make_vbox(GtkWidget *dialog) {
    GtkWidget *v = gtk_box_new(GTK_ORIENTATION_VERTICAL, 15);
    gtk_container_set_border_width(GTK_CONTAINER(v), 15);
    gtk_container_add(GTK_CONTAINER(gtk_dialog_get_content_area(GTK_DIALOG(dialog))), v);
    return v;
}
static GtkWidget *make_grid(GtkWidget *vbox) {
    GtkWidget *g = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(g), 12); 
    gtk_grid_set_column_spacing(GTK_GRID(g), 15);
    gtk_box_pack_start(GTK_BOX(vbox), g, FALSE, FALSE, 0);
    return g;
}
static GtkWidget *make_button_row(GtkWidget *vbox) {
    GtkWidget *bb = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_box_pack_start(GTK_BOX(bb), gtk_label_new(NULL), TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(vbox), bb, FALSE, FALSE, 10);
    return bb;
}

void show_allocate_memory_dialog() {
    if (!process_list_store) { 
        show_error_dialog("Process table not initialized.\nPlease go to Process Management first."); 
        return; 
    }
    int ec = 0; 
    GtkTreeIter iter; 
    gboolean valid = gtk_tree_model_get_iter_first(GTK_TREE_MODEL(process_list_store), &iter);
    while (valid) {
        int pid; 
        gchar *s = NULL;
        gtk_tree_model_get(GTK_TREE_MODEL(process_list_store), &iter, 0, &pid, 2, &s, -1);
        if (s && !is_process_allocated(pid) && (strcmp(s,"NEW") == 0 || strcmp(s, "READY") == 0)) ec++;
        if (s) g_free(s); 
        valid = gtk_tree_model_iter_next(GTK_TREE_MODEL(process_list_store), &iter);
    }
    if (!ec) { 
        show_error_dialog("No eligible processes for memory allocation.\nProcesses must be in NEW or READY state and not already have allocated memory."); 
        return; 
    }

    GtkWidget *dialog = make_dialog("Allocate Memory", 400, 220);
    GtkWidget *vbox = make_vbox(dialog);
    GtkWidget *grid = make_grid(vbox);

    GtkWidget *pl = gtk_label_new("Process PID: "); 
    gtk_widget_set_halign(pl, GTK_ALIGN_START);
    gtk_grid_attach(GTK_GRID(grid), pl, 0, 0, 1, 1);
    GtkWidget *pc = gtk_combo_box_text_new();
    valid = gtk_tree_model_get_iter_first(GTK_TREE_MODEL(process_list_store), &iter);
    while (valid) {
        int pid; 
        gchar *n = NULL;
        gchar *s = NULL;
        gtk_tree_model_get(GTK_TREE_MODEL(process_list_store), &iter, 0, &pid, 1, &n, 2, &s, -1);
        if (s && !is_process_allocated(pid) && (strcmp(s,"NEW") == 0 || strcmp(s, "READY") == 0) && n) {
            char disp[50]; 
            snprintf(disp, sizeof(disp), "%d - %s", pid, n);
            gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(pc), disp);
        }
        if (n) g_free(n); 
        if (s) g_free(s);
        valid = gtk_tree_model_iter_next(GTK_TREE_MODEL(process_list_store), &iter);
    }
    if (gtk_combo_box_get_active(GTK_COMBO_BOX(pc)) < 0) gtk_combo_box_set_active(GTK_COMBO_BOX(pc), 0);
    gtk_widget_set_size_request(pc, 200, -1); 
    gtk_grid_attach(GTK_GRID(grid), pc, 1, 0, 1, 1);

    GtkWidget *sl = gtk_label_new("Allocation Strategy: "); 
    gtk_widget_set_halign(sl, GTK_ALIGN_START);
    gtk_grid_attach(GTK_GRID(grid), sl, 0, 1, 1, 1);
    GtkWidget *sc = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(sc), "First-Fit");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(sc), "Best-Fit");
    gtk_combo_box_set_active(GTK_COMBO_BOX(sc), 0);
    gtk_widget_set_size_request(sc, 200, -1); 
    gtk_grid_attach(GTK_GRID(grid), sc, 1, 1, 1, 1);

    gtk_box_pack_start(GTK_BOX(vbox), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), FALSE, FALSE, 5);
    GtkWidget *info = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(info),"<span size='small' foreground='gray'> Select a process and allocation strategy </span>");
    gtk_label_set_xalign(GTK_LABEL(info),0.0); gtk_box_pack_start(GTK_BOX(vbox), info, FALSE, FALSE, 0);

    GtkWidget *bb = make_button_row(vbox);
    GtkWidget *ba = gtk_button_new_with_label("Allocate");
    GtkWidget *bc = gtk_button_new_with_label("Cancel");
    gtk_widget_set_size_request(ba, 80, 35); 
    gtk_widget_set_size_request(bc, 80, 35);
    g_object_set_data(G_OBJECT(dialog), "pid_combo", pc); 
    g_object_set_data(G_OBJECT(dialog), "strategy_combo", sc);
    g_signal_connect(ba, "clicked", G_CALLBACK(do_allocate_memory), dialog);
    g_signal_connect_swapped(bc, "clicked", G_CALLBACK(gtk_widget_destroy), dialog);
    gtk_box_pack_start(GTK_BOX(bb), ba, FALSE, FALSE, 5); 
    gtk_box_pack_start(GTK_BOX(bb), bc, FALSE, FALSE, 5);
    gtk_widget_show_all(dialog);
}

void show_deallocate_memory_dialog() {
    int ha = 0;
    for (int i = 0; i < memory_block_count; i++) {
        if (memory_blocks[i].occupied_by_pid! = -1) { 
            ha = 1; 
            break; 
        }
    }
    if (!ha) { 
        show_error_dialog("No processes have allocated memory."); 
        return; 
    }

    GtkWidget *dialog = make_dialog("Deallocate Memory", 400, 180);
    GtkWidget *vbox = make_vbox(dialog);
    GtkWidget *grid = make_grid(vbox);

    GtkWidget *pl = gtk_label_new("Process PID (with allocated memory): "); 
    gtk_widget_set_halign(pl, GTK_ALIGN_START);
    gtk_grid_attach(GTK_GRID(grid), pl, 0, 0, 1, 1);
    GtkWidget *pc = gtk_combo_box_text_new();
    for (int i = 0; i < memory_block_count; i++) {
        if (memory_blocks[i].occupied_by_pid != -1) {
            int pid = memory_blocks[i].occupied_by_pid; 
            char name[30];
            if (get_process_name(pid, name, sizeof(name))) {
                char disp[50]; 
                snprintf(disp,sizeof(disp), "%d - %s", pid, name);
                gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(pc), disp);
            }
        }
    }
    gtk_combo_box_set_active(GTK_COMBO_BOX(pc), 0);
    gtk_widget_set_size_request(pc, 200, -1); 
    gtk_grid_attach(GTK_GRID(grid), pc, 1, 0, 1, 1);

    gtk_box_pack_start(GTK_BOX(vbox), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), FALSE, FALSE, 5);
    GtkWidget *info = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(info), "<span size='small' foreground='gray'> Select a process to deallocate its memory </span>");
    gtk_label_set_xalign(GTK_LABEL(info), 0.0); 
    gtk_box_pack_start(GTK_BOX(vbox), info, FALSE, FALSE, 0);

    GtkWidget *bb = make_button_row(vbox);
    GtkWidget *bd = gtk_button_new_with_label("Deallocate");
    GtkWidget *bc = gtk_button_new_with_label("Cancel");
    gtk_widget_set_size_request(bd, 80, 35); 
    gtk_widget_set_size_request(bc, 80, 35);
    g_object_set_data(G_OBJECT(dialog), "pid_combo", pc);
    g_signal_connect(bd, "clicked", G_CALLBACK(do_deallocate_memory), dialog);
    g_signal_connect_swapped(bc, "clicked", G_CALLBACK(gtk_widget_destroy), dialog);
    gtk_box_pack_start(GTK_BOX(bb), bd, FALSE, FALSE, 5); 
    gtk_box_pack_start(GTK_BOX(bb), bc, FALSE, FALSE, 5);
    gtk_widget_show_all(dialog);
}

void show_memory_management_screen() {
    if (current_screen) gtk_widget_destroy(current_screen);
    current_screen = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_widget_set_hexpand(current_screen, TRUE); 
    gtk_widget_set_vexpand(current_screen, TRUE);

    GtkWidget *bb = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_box_pack_start(GTK_BOX(current_screen), bb, FALSE, FALSE, 2);

    GtkWidget *ba = gtk_button_new_with_label("Allocate Memory");
    GtkWidget *bd = gtk_button_new_with_label("Deallocate Memory");
    GtkWidget *bf = gtk_button_new_with_label("View Fragmentation");
    gtk_widget_set_size_request(ba, 150, 40); 
    gtk_widget_set_size_request(bd, 150, 40); 
    gtk_widget_set_size_request(bf, 150, 40);
    g_signal_connect(ba, "clicked", G_CALLBACK(show_allocate_memory_dialog), NULL);
    g_signal_connect(bd, "clicked", G_CALLBACK(show_deallocate_memory_dialog), NULL);
    g_signal_connect(bf, "clicked", G_CALLBACK(show_fragmentation_report), NULL);
    gtk_box_pack_start(GTK_BOX(bb), ba, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(bb), bd, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(bb), bf, FALSE, FALSE, 0);

    GtkWidget *lbl = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(lbl), "<b>Memory Table</b>"); 
    gtk_label_set_xalign(GTK_LABEL(lbl), 0.0);
    gtk_box_pack_start(GTK_BOX(current_screen), lbl, FALSE, FALSE, 10);

    GtkWidget *sw = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(sw), GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_vexpand(sw, TRUE);
    gtk_box_pack_start(GTK_BOX(current_screen), sw, TRUE, TRUE, 0);

    memory_table_view = gtk_tree_view_new();
    memory_list_store = gtk_list_store_new(5, G_TYPE_INT, G_TYPE_INT, G_TYPE_INT, G_TYPE_STRING, G_TYPE_INT);
    gtk_tree_view_set_model(GTK_TREE_VIEW(memory_table_view), GTK_TREE_MODEL(memory_list_store));

    struct {  
        const char *t; 
        int col; 
        int w; 
    } mc[] = {
        {"Block", 0, 80},
        {"Total (KB)", 1, 100},
        {"Free (KB)", 2, 100},
        {"Status", 3, 120},
        {"PID", 4, 80}
    };
    for (int i = 0; i < 5; i++) {
        GtkCellRenderer *r = gtk_cell_renderer_text_new();
        GtkTreeViewColumn *c = gtk_tree_view_column_new_with_attributes(mc[i].t, r, "text", mc[i].col, NULL);
        gtk_tree_view_column_set_min_width(c, mc[i].w); 
        gtk_tree_view_append_column(GTK_TREE_VIEW(memory_table_view), c);
    }
    gtk_container_add(GTK_CONTAINER(sw), memory_table_view);

    int used = 0;
    int free = 0;
    for (int i = 0; i < memory_block_count; i++) {
        if (strcmp(memory_blocks[i].status, "OCCUPIED") == 0) used += memory_blocks[i].total_size - memory_blocks[i].free_size;
        else free += memory_blocks[i].free_size;
    }
    GtkWidget *sum = gtk_label_new(NULL); 
    char st[512];
    snprintf(st, sizeof(st), "<span size='large' weight='bold' foreground='#2c3e50'> Total Memory: %d KB    |    Used: %d KB    |    Free: %d KB </span>", total_memory, used, free);
    gtk_label_set_markup(GTK_LABEL(sum), st); 
    gtk_label_set_xalign(GTK_LABEL(sum), 0.0);
    gtk_box_pack_start(GTK_BOX(current_screen), sum, FALSE, FALSE, 15);

    refresh_memory_table_display();
    gtk_container_add(GTK_CONTAINER(content_area), current_screen);
    gtk_widget_show_all(content_area);
}

// ============ DEADLOCK MANAGEMENT ============

void refresh_resource_table_display() {
    if (!resource_list_store) return;
    gtk_list_store_clear(resource_list_store);
    for (int i = 0; i < NUM_RESOURCES; i++) {
        int used = total_resources[i] - available_resources[i];
        if (used < 0) used = 0; 
        if (available_resources[i] < 0) available_resources[i] = 0;
        GtkTreeIter it; 
        gtk_list_store_append(resource_list_store, &it);
        gtk_list_store_set(resource_list_store, &it, 0, resource_names[i], 1, available_resources[i], 2, total_resources[i], 3, used, -1);
    }
}

void refresh_allocation_table_display() {
    if (!allocation_list_store) return;
    gtk_list_store_clear(allocation_list_store);
    GtkTreeIter iter; 
    gboolean valid = gtk_tree_model_get_iter_first(GTK_TREE_MODEL(process_list_store), &iter);
    int idx = 0;
    while (valid) {
        int pid; 
        gchar *name = NULL;
        gtk_tree_model_get(GTK_TREE_MODEL(process_list_store), &iter, 0, &pid, 1, &name, -1);
        int ha = 0; 
        for (int i = 0; i < NUM_RESOURCES; i++) {
            if (allocation_resources[idx][i] > 0) { 
                ha = 1; 
                break; 
            }
        }
        if (ha && name) {
            GtkTreeIter ai; 
            gtk_list_store_append(allocation_list_store, &ai);
            gtk_list_store_set(allocation_list_store, &ai, 0, pid, 1, name, 2, allocation_resources[idx][0], 3, allocation_resources[idx][1], 4, allocation_resources[idx][2], 5, allocation_resources[idx][3], 6, allocation_resources[idx][4], -1);
        }
        if (name) g_free(name); idx++;
        valid = gtk_tree_model_iter_next(GTK_TREE_MODEL(process_list_store), &iter);
    }
}

int is_safe_state() {
    int work[NUM_RESOURCES];
    int finish[MAX_PROCESSES];
    for (int i = 0; i < NUM_RESOURCES; i++) { 
        work[i] = available_resources[i]; 
        if (work[i] < 0) work[i] = 0; 
    }
    for (int i = 0; i < MAX_PROCESSES; i++) finish[i] = 0;
    int found;
    do {
        found = 0;
        GtkTreeIter iter; 
        gboolean valid = gtk_tree_model_get_iter_first(GTK_TREE_MODEL(process_list_store), &iter);
        int idx = 0;
        while (valid) {
            char state[20]; 
            gtk_tree_model_get(GTK_TREE_MODEL(process_list_store), &iter, 2, &state, -1);
            if (!finish[idx] && strcmp(state, "TERMINATED") != 0) {
                int ok = 1; 
                for (int i = 0; i < NUM_RESOURCES; i++) {
                    if (need_resources[idx][i] > work[i]) { 
                        ok = 0; 
                        break; 
                    }
                }
                if (ok) {
                    for (int i = 0; i < NUM_RESOURCES; i++) work[i] += allocation_resources[idx][i];
                    finish[idx] = 1; found = 1;
                }
            }
            idx++; 
            valid = gtk_tree_model_iter_next(GTK_TREE_MODEL(process_list_store), &iter);
        }
    } while (found);
    GtkTreeIter iter; 
    gboolean valid = gtk_tree_model_get_iter_first(GTK_TREE_MODEL(process_list_store), &iter);
    int idx = 0;
    while (valid) {
        char state[20]; 
        gtk_tree_model_get(GTK_TREE_MODEL(process_list_store), &iter, 2, &state, -1);
        if (strcmp(state, "TERMINATED") != 0 && !finish[idx]) return 0;
        idx++; 
        valid = gtk_tree_model_iter_next(GTK_TREE_MODEL(process_list_store), &iter);
    }
    return 1;
}

void check_safety_state() {
    if (is_safe_state()) { 
        show_info_dialog("System is in a SAFE STATE\nNo deadlock detected."); 
        log_event_to_file("System safety check: SAFE STATE"); 
    } else { 
        show_error_dialog("System is in an UNSAFE STATE\nDeadlock may occur!"); 
        log_event_to_file("System safety check: UNSAFE STATE - Deadlock may occur"); 
    }
}

void on_pid_combo_changed(GtkComboBox *combo, gpointer user_data) {
    ResourceEntries *e = (ResourceEntries *)user_data; 
    if (!e) return;
    const char *pt = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(combo)); 
    if (!pt) return;
    int pid; 
    sscanf(pt, "%d", &pid);
    char pn[30]; 
    if (!get_process_name(pid, pn, sizeof(pn))) return;
    int tt = get_task_type(pn);
    int rel[NUM_RESOURCES] = {0};
    if (tt == 0) { 
        rel[0] = 1; 
        rel[1] = 1; 
    } else if (tt == 1) { 
        rel[2] = 1; 
        rel[3] = 1; 
    } else if (tt == 2) { 
        rel[4] = 1; 
    }
    for (int i = 0; i < NUM_RESOURCES; i++) {
        gtk_widget_set_sensitive(e -> max_entries[i], rel[i]);
        gtk_widget_set_sensitive(e -> req_entries[i], rel[i]);
        if (!rel[i]) {
            gtk_entry_set_text(GTK_ENTRY(e -> max_entries[i]), ""); 
            gtk_entry_set_text(GTK_ENTRY(e -> req_entries[i]), "");
            gtk_entry_set_placeholder_text(GTK_ENTRY(e -> max_entries[i]), "Not applicable");
            gtk_entry_set_placeholder_text(GTK_ENTRY(e -> req_entries[i]), "Not applicable");
        } else {
            gtk_entry_set_placeholder_text(GTK_ENTRY(e -> max_entries[i]), "0");
            gtk_entry_set_placeholder_text(GTK_ENTRY(e -> req_entries[i]), "0");
        }
    }
}

void do_request_resources(GtkWidget *widget, gpointer data) {
    GtkWidget *dialog = GTK_WIDGET(data);
    GtkWidget *pc = GTK_WIDGET(g_object_get_data(G_OBJECT(dialog), "pid_combo"));
    GtkWidget *me[NUM_RESOURCES], *re[NUM_RESOURCES];
    for (int i = 0; i < NUM_RESOURCES; i++) {
        char n[50]; 
        sprintf(n, "max_entry_%d" ,i); 
        me[i] = GTK_WIDGET(g_object_get_data(G_OBJECT(dialog), n));
        sprintf(n, "req_entry_%d", i); 
        re[i] = GTK_WIDGET(g_object_get_data(G_OBJECT(dialog), n));
    }
    const char *pt = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(pc));
    if (!pt) { 
        show_error_dialog("Please select a process"); 
        return; 
    }
    int pid; 
    sscanf(pt, "%d", &pid);
    int pi = get_process_index(pid);
    if (pi == -1) { 
        show_error_dialog("Process not found"); 
        gtk_widget_destroy(dialog); 
        return; 
    }
    char pn[30]; 
    get_process_name(pid, pn, sizeof(pn));
    int tt = get_task_type(pn);
    int rel[NUM_RESOURCES] = {0};
    if (tt == 0) {
        rel[0] = 1;
        rel[1] = 1;
    } else if(tt == 1) {
        rel[2] = 1;
        rel[3] = 1;
    } else if(tt == 2) {
        rel[4] = 1;
    }

    int md[NUM_RESOURCES] = {0};
    for (int i = 0; i < NUM_RESOURCES; i++) {
        if (!rel[i]) continue;
        const char *t = gtk_entry_get_text(GTK_ENTRY(me[i]));
        if (!t || !strlen(t)) { 
            show_error_dialog("Maximum demand for %s cannot be empty.\nPlease enter a valid number (0 - %d).", resource_names[i], total_resources[i]); 
            return; 
        }
        if (!is_valid_integer(t)) { 
            show_error_dialog("Invalid input for %s maximum demand.\nPlease enter a valid positive integer (0 - %d).", resource_names[i], total_resources[i]); 
            return; 
        }
        md[i] = atoi(t);
        if (md[i] < 0 || md[i] > total_resources[i]) { 
            show_error_dialog("Maximum demand for %s must be between 0 and %d.\nYou entered: %d", resource_names[i], total_resources[i], md[i]); 
            return; 
        }
        maximum_resources[pi][i] = md[i];
    }
    int req[NUM_RESOURCES] = {0};
    for (int i = 0; i < NUM_RESOURCES; i++) {
        if (!rel[i]) continue;
        const char *t = gtk_entry_get_text(GTK_ENTRY(re[i]));
        if (!t || !strlen(t)) { 
            show_error_dialog("Request for %s cannot be empty.\nPlease enter a valid number (0 - %d).", resource_names[i], md[i]); 
            return; 
        }
        if (!is_valid_integer(t)) { 
            show_error_dialog("Invalid input for %s request.\nPlease enter a valid positive integer (0 - %d).", resource_names[i], md[i]); 
            return; 
        }
        req[i] = atoi(t);
        if (req[i] < 0 || req[i] > md[i]) { 
            show_error_dialog("Request for %s must be between 0 and %d (your maximum demand).\nYou requested: %d", resource_names[i], md[i], req[i]); 
            return; 
        }
        if (req[i] > available_resources[i]) { 
            show_error_dialog("Not enough %s available.\nAvailable: %d, Requested: %d\nCannot allocate more than available.", resource_names[i], available_resources[i], req[i]); 
            return; 
        }
    }
    for (int i = 0; i < NUM_RESOURCES; i++) {
        if (rel[i]) { 
            available_resources[i] -= req[i]; 
            allocation_resources[pi][i] += req[i]; 
            need_resources[pi][i] = maximum_resources[pi][i] - allocation_resources[pi][i]; 
        }
    }
    if (is_safe_state()) {
        char le[200]; 
        sprintf(le, "Resources granted to Process %d (%s) - Safe state confirmed", pid, pn); 
        log_event_to_file(le);
        refresh_resource_table_display(); 
        refresh_allocation_table_display(); 
        check_and_update_process_state(pid);
        show_info_dialog("Resources granted to Process %d (%s)\nSystem remains in SAFE state.", pid, pn);
        gtk_widget_destroy(dialog);
    } else {
        for (int i = 0; i < NUM_RESOURCES; i++) {
            if (rel[i]) { 
                available_resources[i] += req[i]; 
                allocation_resources[pi][i] -= req[i]; 
                need_resources[pi][i] = maximum_resources[pi][i] - allocation_resources[pi][i]; 
            }
        }
        show_error_dialog("Request denied!\nThis allocation would put the system in an UNSAFE STATE.\nThe Banker's Algorithm prevents deadlock by denying this request.");
        char le[200]; 
        sprintf(le, "Resource request DENIED for Process %d (%s) - Unsafe state detected", pid, pn); 
        log_event_to_file(le);
    }
}

void do_release_resources(GtkWidget *widget, gpointer data) {
    GtkWidget *dialog = GTK_WIDGET(data);
    GtkWidget *pc = GTK_WIDGET(g_object_get_data(G_OBJECT(dialog), "pid_combo"));
    const char *pt = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(pc));
    if (!pt) { 
        show_error_dialog("Please select a process"); 
        return; 
    }
    int pid; 
    sscanf(pt, "%d", &pid);
    int pi = get_process_index(pid);
    if (pi == -1) { 
        show_error_dialog("Process not found"); 
        gtk_widget_destroy(dialog); 
        return; 
    }
    char pn[30]; 
    get_process_name(pid, pn, sizeof(pn));
    for (int i = 0; i < NUM_RESOURCES; i++) {
        if (allocation_resources[pi][i]>0) { 
            available_resources[i] += allocation_resources[pi][i]; 
            allocation_resources[pi][i] =  0; 
        }
        need_resources[pi][i] = 0; 
        maximum_resources[pi][i] = 0;
    }
    char le[100]; 
    sprintf(le, "Resources released by Process %d (%s)", pid, pn); 
    log_event_to_file(le);
    refresh_resource_table_display(); 
    refresh_allocation_table_display();
    show_info_dialog("All resources released for Process %d (%s)", pid, pn);
    gtk_widget_destroy(dialog);
}

void show_request_resources_dialog() {
    if (!process_list_store) { show_error_dialog("Process table not initialized.\nPlease go to Process Management first."); return; }
    int ec=0; GtkTreeIter iter; gboolean valid=gtk_tree_model_get_iter_first(GTK_TREE_MODEL(process_list_store),&iter);
    while (valid) {
        gchar *s=NULL; gtk_tree_model_get(GTK_TREE_MODEL(process_list_store),&iter,2,&s,-1);
        if (s && strcmp(s,"TERMINATED")!=0 && strcmp(s,"WAITING")!=0) ec++;
        if (s) g_free(s); valid=gtk_tree_model_iter_next(GTK_TREE_MODEL(process_list_store),&iter);
    }
    if (!ec) { show_error_dialog("No eligible processes for resource request.\nProcesses must be in NEW or READY state (not suspended/WAITING)."); return; }

    GtkWidget *dialog=make_dialog("Request Resources",550,500);
    GtkWidget *vbox=make_vbox(dialog), *grid=make_grid(vbox);

    GtkWidget *pl=gtk_label_new("Select Process PID:"); gtk_widget_set_halign(pl,GTK_ALIGN_START);
    gtk_grid_attach(GTK_GRID(grid),pl,0,0,1,1);
    GtkWidget *pc=gtk_combo_box_text_new();
    valid=gtk_tree_model_get_iter_first(GTK_TREE_MODEL(process_list_store),&iter);
    while (valid) {
        int pid; gchar *n=NULL, *s=NULL;
        gtk_tree_model_get(GTK_TREE_MODEL(process_list_store),&iter,0,&pid,1,&n,2,&s,-1);
        if (s && strcmp(s,"TERMINATED")!=0 && strcmp(s,"WAITING")!=0 && n) {
            char disp[60]; snprintf(disp,sizeof(disp),"%d - %s (%s)",pid,n,s);
            gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(pc),disp);
        }
        if (n) g_free(n); if (s) g_free(s);
        valid=gtk_tree_model_iter_next(GTK_TREE_MODEL(process_list_store),&iter);
    }
    gtk_combo_box_set_active(GTK_COMBO_BOX(pc),0);
    gtk_widget_set_size_request(pc,250,-1); gtk_grid_attach(GTK_GRID(grid),pc,1,0,1,1);

    gtk_box_pack_start(GTK_BOX(vbox),gtk_separator_new(GTK_ORIENTATION_HORIZONTAL),FALSE,FALSE,5);

    GtkWidget *ml=gtk_label_new(NULL); gtk_label_set_markup(GTK_LABEL(ml),"<b>Maximum Demand</b>");
    gtk_label_set_xalign(GTK_LABEL(ml),0.0); gtk_box_pack_start(GTK_BOX(vbox),ml,FALSE,FALSE,5);
    GtkWidget *mgrid=gtk_grid_new(); gtk_grid_set_row_spacing(GTK_GRID(mgrid),8); gtk_grid_set_column_spacing(GTK_GRID(mgrid),10);
    gtk_box_pack_start(GTK_BOX(vbox),mgrid,FALSE,FALSE,0);
    GtkWidget *me[NUM_RESOURCES];
    for (int i=0; i<NUM_RESOURCES; i++) {
        GtkWidget *lbl=gtk_label_new(resource_names[i]); gtk_widget_set_halign(lbl,GTK_ALIGN_START);
        gtk_grid_attach(GTK_GRID(mgrid),lbl,0,i,1,1);
        me[i]=gtk_entry_new(); gtk_entry_set_placeholder_text(GTK_ENTRY(me[i]),"0");
        gtk_widget_set_size_request(me[i],100,-1); gtk_grid_attach(GTK_GRID(mgrid),me[i],1,i,1,1);
    }

    GtkWidget *rl=gtk_label_new(NULL); gtk_label_set_markup(GTK_LABEL(rl),"<b>Actual Request</b>");
    gtk_label_set_xalign(GTK_LABEL(rl),0.0); gtk_box_pack_start(GTK_BOX(vbox),rl,FALSE,FALSE,5);
    GtkWidget *rgrid=gtk_grid_new(); gtk_grid_set_row_spacing(GTK_GRID(rgrid),8); gtk_grid_set_column_spacing(GTK_GRID(rgrid),10);
    gtk_box_pack_start(GTK_BOX(vbox),rgrid,FALSE,FALSE,0);
    GtkWidget *re[NUM_RESOURCES];
    for (int i=0; i<NUM_RESOURCES; i++) {
        GtkWidget *lbl=gtk_label_new(resource_names[i]); gtk_widget_set_halign(lbl,GTK_ALIGN_START);
        gtk_grid_attach(GTK_GRID(rgrid),lbl,0,i,1,1);
        re[i]=gtk_entry_new(); gtk_entry_set_placeholder_text(GTK_ENTRY(re[i]),"0");
        gtk_widget_set_size_request(re[i],100,-1); gtk_grid_attach(GTK_GRID(rgrid),re[i],1,i,1,1);
    }

    ResourceEntries *entries=g_new(ResourceEntries,1);
    for (int i=0; i<NUM_RESOURCES; i++) { entries->max_entries[i]=me[i]; entries->req_entries[i]=re[i]; }
    g_signal_connect(pc,"changed",G_CALLBACK(on_pid_combo_changed),entries);

    GtkWidget *info=gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(info),"<span size='small' foreground='gray'>Enter maximum demand and actual request for resources\nBanker's Algorithm will check for safe state</span>");
    gtk_label_set_xalign(GTK_LABEL(info),0.0); gtk_box_pack_start(GTK_BOX(vbox),info,FALSE,FALSE,5);

    GtkWidget *bb=make_button_row(vbox);
    GtkWidget *br=gtk_button_new_with_label("Request"), *bc=gtk_button_new_with_label("Cancel");
    gtk_widget_set_size_request(br,80,35); gtk_widget_set_size_request(bc,80,35);
    g_object_set_data(G_OBJECT(dialog),"pid_combo",pc);
    for (int i=0; i<NUM_RESOURCES; i++) {
        char n[50]; sprintf(n,"max_entry_%d",i); g_object_set_data(G_OBJECT(dialog),n,me[i]);
        sprintf(n,"req_entry_%d",i); g_object_set_data(G_OBJECT(dialog),n,re[i]);
    }
    g_signal_connect(br,"clicked",G_CALLBACK(do_request_resources),dialog);
    g_signal_connect_swapped(bc,"clicked",G_CALLBACK(gtk_widget_destroy),dialog);
    g_signal_connect_swapped(dialog,"destroy",G_CALLBACK(g_free),entries);
    gtk_box_pack_start(GTK_BOX(bb),br,FALSE,FALSE,5); gtk_box_pack_start(GTK_BOX(bb),bc,FALSE,FALSE,5);
    gtk_widget_show_all(dialog);
    on_pid_combo_changed(GTK_COMBO_BOX(pc),entries);
}

void show_release_resources_dialog() {
    int ha=0;
    for (int i=0; i<MAX_PROCESSES&&!ha; i++) for (int j=0; j<NUM_RESOURCES; j++) if (allocation_resources[i][j]>0) { ha=1; break; }
    if (!ha) { show_error_dialog("No processes have allocated resources."); return; }

    GtkWidget *dialog=make_dialog("Release Resources",400,180);
    GtkWidget *vbox=make_vbox(dialog), *grid=make_grid(vbox);

    GtkWidget *pl=gtk_label_new("Process PID (with allocated resources):"); gtk_widget_set_halign(pl,GTK_ALIGN_START);
    gtk_grid_attach(GTK_GRID(grid),pl,0,0,1,1);
    GtkWidget *pc=gtk_combo_box_text_new();
    for (int i=0; i<MAX_PROCESSES; i++) {
        int hr=0; for (int j=0; j<NUM_RESOURCES; j++) if (allocation_resources[i][j]>0) { hr=1; break; }
        if (hr) {
            GtkTreeIter iter; gboolean valid=gtk_tree_model_get_iter_first(GTK_TREE_MODEL(process_list_store),&iter);
            int idx=0;
            while (valid) {
                if (idx==i) {
                    int pid; gchar *n=NULL;
                    gtk_tree_model_get(GTK_TREE_MODEL(process_list_store),&iter,0,&pid,1,&n,-1);
                    if (n) { char disp[50]; snprintf(disp,sizeof(disp),"%d - %s",pid,n); gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(pc),disp); g_free(n); }
                    break;
                }
                idx++; valid=gtk_tree_model_iter_next(GTK_TREE_MODEL(process_list_store),&iter);
            }
        }
    }
    gtk_combo_box_set_active(GTK_COMBO_BOX(pc),0); gtk_widget_set_size_request(pc,200,-1);
    gtk_grid_attach(GTK_GRID(grid),pc,1,0,1,1);

    gtk_box_pack_start(GTK_BOX(vbox),gtk_separator_new(GTK_ORIENTATION_HORIZONTAL),FALSE,FALSE,5);
    GtkWidget *info=gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(info),"<span size='small' foreground='gray'>Select a process to release all its resources</span>");
    gtk_label_set_xalign(GTK_LABEL(info),0.0); gtk_box_pack_start(GTK_BOX(vbox),info,FALSE,FALSE,0);

    GtkWidget *bb=make_button_row(vbox);
    GtkWidget *br=gtk_button_new_with_label("Release All"), *bc=gtk_button_new_with_label("Cancel");
    gtk_widget_set_size_request(br,80,35); gtk_widget_set_size_request(bc,80,35);
    g_object_set_data(G_OBJECT(dialog),"pid_combo",pc);
    g_signal_connect(br,"clicked",G_CALLBACK(do_release_resources),dialog);
    g_signal_connect_swapped(bc,"clicked",G_CALLBACK(gtk_widget_destroy),dialog);
    gtk_box_pack_start(GTK_BOX(bb),br,FALSE,FALSE,5); gtk_box_pack_start(GTK_BOX(bb),bc,FALSE,FALSE,5);
    gtk_widget_show_all(dialog);
}

void show_deadlock_management_screen() {
    if (current_screen) gtk_widget_destroy(current_screen);
    current_screen=gtk_box_new(GTK_ORIENTATION_VERTICAL,5);
    gtk_widget_set_hexpand(current_screen,TRUE); gtk_widget_set_vexpand(current_screen,TRUE);

    GtkWidget *bb=gtk_box_new(GTK_ORIENTATION_HORIZONTAL,10);
    gtk_box_pack_start(GTK_BOX(current_screen),bb,FALSE,FALSE,2);
    GtkWidget *br=gtk_button_new_with_label("Request Resources");
    GtkWidget *bl=gtk_button_new_with_label("Release Resources");
    GtkWidget *bc=gtk_button_new_with_label("Check Safety State");
    gtk_widget_set_size_request(br,150,40); gtk_widget_set_size_request(bl,150,40); gtk_widget_set_size_request(bc,150,40);
    g_signal_connect(br,"clicked",G_CALLBACK(show_request_resources_dialog),NULL);
    g_signal_connect(bl,"clicked",G_CALLBACK(show_release_resources_dialog),NULL);
    g_signal_connect(bc,"clicked",G_CALLBACK(check_safety_state),NULL);
    gtk_box_pack_start(GTK_BOX(bb),br,FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(bb),bl,FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(bb),bc,FALSE,FALSE,0);

    GtkWidget *rtl=gtk_label_new(NULL); gtk_label_set_markup(GTK_LABEL(rtl),"<b>Resource Table</b>");
    gtk_label_set_xalign(GTK_LABEL(rtl),0.0); gtk_box_pack_start(GTK_BOX(current_screen),rtl,FALSE,FALSE,10);

    GtkWidget *rsw=gtk_scrolled_window_new(NULL,NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(rsw),GTK_POLICY_AUTOMATIC,GTK_POLICY_AUTOMATIC);
    gtk_widget_set_size_request(rsw,-1,180); gtk_box_pack_start(GTK_BOX(current_screen),rsw,FALSE,FALSE,0);

    resource_table_view=gtk_tree_view_new();
    resource_list_store=gtk_list_store_new(4,G_TYPE_STRING,G_TYPE_INT,G_TYPE_INT,G_TYPE_INT);
    gtk_tree_view_set_model(GTK_TREE_VIEW(resource_table_view),GTK_TREE_MODEL(resource_list_store));

    struct { const char *t; int col; int w; } rc[]={{"Resource",0,120},{"Available",1,80},{"Total",2,80},{"Used",3,80}};
    for (int i=0; i<4; i++) {
        GtkCellRenderer *r=gtk_cell_renderer_text_new();
        GtkTreeViewColumn *c=gtk_tree_view_column_new_with_attributes(rc[i].t,r,"text",rc[i].col,NULL);
        gtk_tree_view_column_set_min_width(c,rc[i].w); gtk_tree_view_append_column(GTK_TREE_VIEW(resource_table_view),c);
    }
    gtk_container_add(GTK_CONTAINER(rsw),resource_table_view);
    refresh_resource_table_display();

    GtkWidget *atl=gtk_label_new(NULL); gtk_label_set_markup(GTK_LABEL(atl),"<b>Allocation Table</b>");
    gtk_label_set_xalign(GTK_LABEL(atl),0.0); gtk_box_pack_start(GTK_BOX(current_screen),atl,FALSE,FALSE,10);

    GtkWidget *asw=gtk_scrolled_window_new(NULL,NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(asw),GTK_POLICY_AUTOMATIC,GTK_POLICY_AUTOMATIC);
    gtk_widget_set_vexpand(asw,TRUE); gtk_box_pack_start(GTK_BOX(current_screen),asw,TRUE,TRUE,0);

    allocation_table_view=gtk_tree_view_new();
    allocation_list_store=gtk_list_store_new(7,G_TYPE_INT,G_TYPE_STRING,G_TYPE_INT,G_TYPE_INT,G_TYPE_INT,G_TYPE_INT,G_TYPE_INT);
    gtk_tree_view_set_model(GTK_TREE_VIEW(allocation_table_view),GTK_TREE_MODEL(allocation_list_store));

    struct { const char *t; int col; int w; } ac[]={{"PID",0,60},{"Name",1,150},{"Ambulances",2,90},{"Med Kits",3,80},{"Police Cars",4,90},{"Radio Ch.",5,80},{"Fire Trucks",6,90}};
    for (int i=0; i<7; i++) {
        GtkCellRenderer *r=gtk_cell_renderer_text_new();
        GtkTreeViewColumn *c=gtk_tree_view_column_new_with_attributes(ac[i].t,r,"text",ac[i].col,NULL);
        gtk_tree_view_column_set_min_width(c,ac[i].w); gtk_tree_view_append_column(GTK_TREE_VIEW(allocation_table_view),c);
    }
    gtk_container_add(GTK_CONTAINER(asw),allocation_table_view);
    refresh_allocation_table_display();

    gtk_container_add(GTK_CONTAINER(content_area),current_screen);
    gtk_widget_show_all(content_area);
}

// ============ PROCESS MANAGEMENT ============

// Generic dialog for suspend/resume/terminate
static GtkWidget *build_process_action_dialog(const char *title, const char *lbl_text,
        const char *filter_exclude1, const char *filter_include, const char *info_markup, int show_state) {
    if (!process_list_store) { show_error_dialog("Process table not initialized.\nPlease go to Process Management first."); return NULL; }
    int ec=0; GtkTreeIter iter; gboolean valid=gtk_tree_model_get_iter_first(GTK_TREE_MODEL(process_list_store),&iter);
    while (valid) {
        gchar *s=NULL; gtk_tree_model_get(GTK_TREE_MODEL(process_list_store),&iter,2,&s,-1);
        int match = filter_include ? (s&&strcmp(s,filter_include)==0) :
                    (s&&strcmp(s,filter_exclude1)!=0&&(show_state?strcmp(s,"WAITING")!=0:1));
        if (match) ec++;
        if (s) g_free(s); valid=gtk_tree_model_iter_next(GTK_TREE_MODEL(process_list_store),&iter);
    }
    if (!ec) return NULL;

    GtkWidget *dialog=make_dialog(title,400,200);
    GtkWidget *vbox=make_vbox(dialog), *grid=make_grid(vbox);
    GtkWidget *pl=gtk_label_new(lbl_text); gtk_widget_set_halign(pl,GTK_ALIGN_START);
    gtk_grid_attach(GTK_GRID(grid),pl,0,0,1,1);

    GtkWidget *pc=gtk_combo_box_text_new();
    valid=gtk_tree_model_get_iter_first(GTK_TREE_MODEL(process_list_store),&iter);
    while (valid) {
        int pid; gchar *n=NULL, *s=NULL;
        gtk_tree_model_get(GTK_TREE_MODEL(process_list_store),&iter,0,&pid,1,&n,2,&s,-1);
        int match = filter_include ? (s&&strcmp(s,filter_include)==0) :
                    (s&&strcmp(s,filter_exclude1)!=0&&(show_state?strcmp(s,"WAITING")!=0:1));
        if (match && n) {
            char disp[60];
            if (filter_include || !show_state) snprintf(disp,sizeof(disp),"%d - %s",pid,n);
            else snprintf(disp,sizeof(disp),"%d - %s (%s)",pid,n,s);
            gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(pc),disp);
        }
        if (n) g_free(n); if (s) g_free(s);
        valid=gtk_tree_model_iter_next(GTK_TREE_MODEL(process_list_store),&iter);
    }
    gtk_combo_box_set_active(GTK_COMBO_BOX(pc),0); gtk_widget_set_size_request(pc,250,-1);
    gtk_grid_attach(GTK_GRID(grid),pc,1,0,1,1);
    gtk_box_pack_start(GTK_BOX(vbox),gtk_separator_new(GTK_ORIENTATION_HORIZONTAL),FALSE,FALSE,5);

    GtkWidget *info=gtk_label_new(NULL); gtk_label_set_markup(GTK_LABEL(info),info_markup);
    gtk_label_set_xalign(GTK_LABEL(info),0.0); gtk_box_pack_start(GTK_BOX(vbox),info,FALSE,FALSE,0);
    g_object_set_data(G_OBJECT(dialog),"pid_combo",pc);
    return dialog;
}

void on_suspend_confirm_clicked(GtkWidget *widget, gpointer data) {
    GtkWidget *dialog=GTK_WIDGET(data);
    GtkWidget *pc=GTK_WIDGET(g_object_get_data(G_OBJECT(dialog),"pid_combo"));
    const char *pt=gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(pc));
    if (!pt) { show_error_dialog("Please select a process"); return; }
    int pid; sscanf(pt,"%d",&pid); char st[20];
    if (!find_process_state(pid,st,sizeof(st))) { show_error_dialog("Process with PID %d does not exist",pid); gtk_widget_destroy(dialog); return; }
    if (strcmp(st,"TERMINATED")==0) { show_error_dialog("Process %d is already terminated. Cannot suspend a terminated process.",pid); gtk_widget_destroy(dialog); return; }
    if (strcmp(st,"WAITING")==0)    { show_error_dialog("Process %d is already suspended",pid); gtk_widget_destroy(dialog); return; }
    update_process_state_in_table(pid,"WAITING");
    show_info_dialog("Process %d has been suspended successfully.",pid);
    char le[100]; sprintf(le,"Process %d suspended (state changed to WAITING)",pid); log_event_to_file(le);
    gtk_widget_destroy(dialog);
}

void show_suspend_process_dialog() {
    GtkWidget *dialog=build_process_action_dialog("Suspend Process","Select Process to Suspend:","TERMINATED",NULL,
        "<span size='small' foreground='gray'>Select a process to suspend (NEW or READY processes only)</span>",1);
    if (!dialog) { show_error_dialog("No processes available to suspend.\nOnly NEW or READY processes can be suspended."); return; }
    GtkWidget *bb=make_button_row(make_vbox(dialog));
    GtkWidget *bs=gtk_button_new_with_label("Suspend"), *bc=gtk_button_new_with_label("Cancel");
    gtk_widget_set_size_request(bs,80,35); gtk_widget_set_size_request(bc,80,35);
    g_signal_connect(bs,"clicked",G_CALLBACK(on_suspend_confirm_clicked),dialog);
    g_signal_connect_swapped(bc,"clicked",G_CALLBACK(gtk_widget_destroy),dialog);
    gtk_box_pack_start(GTK_BOX(bb),bs,FALSE,FALSE,5); gtk_box_pack_start(GTK_BOX(bb),bc,FALSE,FALSE,5);
    gtk_widget_show_all(dialog);
}

void on_resume_confirm_clicked(GtkWidget *widget, gpointer data) {
    GtkWidget *dialog=GTK_WIDGET(data);
    GtkWidget *pc=GTK_WIDGET(g_object_get_data(G_OBJECT(dialog),"pid_combo"));
    const char *pt=gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(pc));
    if (!pt) { show_error_dialog("Please select a process"); return; }
    int pid; sscanf(pt,"%d",&pid); char st[20];
    if (!find_process_state(pid,st,sizeof(st))) { show_error_dialog("Process with PID %d does not exist",pid); gtk_widget_destroy(dialog); return; }
    if (strcmp(st,"TERMINATED")==0) { show_error_dialog("Process %d is terminated. Cannot resume a terminated process.",pid); gtk_widget_destroy(dialog); return; }
    if (strcmp(st,"READY")==0)      { show_error_dialog("Process %d is already in READY state.",pid); gtk_widget_destroy(dialog); return; }
    if (strcmp(st,"NEW")==0)        { show_error_dialog("Process %d is already in NEW state and not suspended.",pid); gtk_widget_destroy(dialog); return; }
    if (strcmp(st,"WAITING")!=0)    { show_error_dialog("Process %d is not suspended. Only suspended processes can be resumed.",pid); gtk_widget_destroy(dialog); return; }
    if (has_all_resources_allocated(pid)) {
        update_process_state_in_table(pid,"READY");
        show_info_dialog("Process %d has been resumed successfully and is now in READY state.",pid);
        char le[100]; sprintf(le,"Process %d resumed (state changed to READY)",pid); log_event_to_file(le);
    } else {
        update_process_state_in_table(pid,"NEW");
        show_info_dialog("Process %d has been resumed successfully and is now in NEW state.\nNote: Process still needs memory and/or resources to become READY.",pid);
        char le[100]; sprintf(le,"Process %d resumed (state changed to NEW - needs memory/resources)",pid); log_event_to_file(le);
    }
    gtk_widget_destroy(dialog);
}

void show_resume_process_dialog() {
    GtkWidget *dialog=build_process_action_dialog("Resume Process","Select Process to Resume:",NULL,"WAITING",
        "<span size='small' foreground='gray'>Select a suspended process to resume</span>",0);
    if (!dialog) { show_error_dialog("No suspended processes available to resume."); return; }
    GtkWidget *bb=make_button_row(make_vbox(dialog));
    GtkWidget *br=gtk_button_new_with_label("Resume"), *bc=gtk_button_new_with_label("Cancel");
    gtk_widget_set_size_request(br,80,35); gtk_widget_set_size_request(bc,80,35);
    g_signal_connect(br,"clicked",G_CALLBACK(on_resume_confirm_clicked),dialog);
    g_signal_connect_swapped(bc,"clicked",G_CALLBACK(gtk_widget_destroy),dialog);
    gtk_box_pack_start(GTK_BOX(bb),br,FALSE,FALSE,5); gtk_box_pack_start(GTK_BOX(bb),bc,FALSE,FALSE,5);
    gtk_widget_show_all(dialog);
}

void on_terminate_confirm_clicked(GtkWidget *widget, gpointer data) {
    GtkWidget *dialog=GTK_WIDGET(data);
    GtkWidget *pc=GTK_WIDGET(g_object_get_data(G_OBJECT(dialog),"pid_combo"));
    const char *pt=gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(pc));
    if (!pt) { show_error_dialog("Please select a process"); return; }
    int pid; sscanf(pt,"%d",&pid); char st[20];
    if (!find_process_state(pid,st,sizeof(st))) { show_error_dialog("Process with PID %d does not exist",pid); gtk_widget_destroy(dialog); return; }
    if (strcmp(st,"TERMINATED")==0) { show_error_dialog("Process %d is already terminated.",pid); gtk_widget_destroy(dialog); return; }
    remove_process_completely(pid);
    show_info_dialog("Process %d has been terminated and removed from the system.",pid);
    char le[100]; sprintf(le,"Process %d terminated",pid); log_event_to_file(le);
    gtk_widget_destroy(dialog);
}

void show_terminate_process_dialog() {
    GtkWidget *dialog=build_process_action_dialog("Terminate Process","Select Process to Terminate:","TERMINATED",NULL,
        "<span size='small' foreground='gray'>WARNING: Terminating a process will free its memory and resources</span>",0);
    if (!dialog) { show_error_dialog("No active processes available to terminate."); return; }
    GtkWidget *bb=make_button_row(make_vbox(dialog));
    GtkWidget *bt=gtk_button_new_with_label("Terminate"), *bc=gtk_button_new_with_label("Cancel");
    gtk_widget_set_size_request(bt,80,35); gtk_widget_set_size_request(bc,80,35);
    g_signal_connect(bt,"clicked",G_CALLBACK(on_terminate_confirm_clicked),dialog);
    g_signal_connect_swapped(bc,"clicked",G_CALLBACK(gtk_widget_destroy),dialog);
    gtk_box_pack_start(GTK_BOX(bb),bt,FALSE,FALSE,5); gtk_box_pack_start(GTK_BOX(bb),bc,FALSE,FALSE,5);
    gtk_widget_show_all(dialog);
}

void on_create_dialog_accept(GtkWidget *widget, gpointer data) {
    GtkWidget *dialog=GTK_WIDGET(data);
    const char *tt=gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(task_combo));
    const char *pt=gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(priority_combo));
    int priority=3;
    if (strstr(pt,"1 -")) priority=1; else if (strstr(pt,"2 -")) priority=2;
    else if (strstr(pt,"4 -")) priority=4; else if (strstr(pt,"5 -")) priority=5;
    int burst=atoi(gtk_entry_get_text(GTK_ENTRY(burst_entry)));
    int mem=atoi(gtk_entry_get_text(GTK_ENTRY(memory_entry)));
    char name[30];
    if (strcmp(tt,"Ambulance Dispatch")==0) strcpy(name,"Ambulance Dispatch");
    else if (strcmp(tt,"Police Unit")==0)   strcpy(name,"Police Unit");
    else                                    strcpy(name,"Fire Brigade");
    if (priority<1||priority>5) { show_error_dialog("Priority must be between 1 and 5"); return; }
    if (burst<=0||burst>1000)   { show_error_dialog("Burst time must be between 1 and 1000 milliseconds"); return; }
    if (mem<=0||mem>1024)       { show_error_dialog("Memory required must be between 1 and 1024 KB"); return; }
    add_process_to_table(next_pid,name,"NEW",priority,burst);
    char le[100]; sprintf(le,"Process %d (%s) created - state: NEW",next_pid,name); log_event_to_file(le);
    next_pid++; gtk_widget_destroy(dialog); create_dialog=NULL;
}

void on_create_dialog_cancel(GtkWidget *widget, gpointer data) { gtk_widget_destroy(GTK_WIDGET(data)); create_dialog=NULL; }

void show_create_process_dialog() {
    create_dialog=make_dialog("Create New Emergency Task",450,300);
    GtkWidget *vbox=make_vbox(create_dialog), *grid=make_grid(vbox);

    struct { const char *lbl; GtkWidget **wref; } rows[]={{"Task Type:",NULL},{"Priority:",NULL},{"Burst Time (ms):",NULL},{"Memory Required (KB):",NULL}};
    for (int i=0; i<4; i++) {
        GtkWidget *l=gtk_label_new(rows[i].lbl); gtk_widget_set_halign(l,GTK_ALIGN_START);
        gtk_grid_attach(GTK_GRID(grid),l,0,i,1,1);
    }

    task_combo=gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(task_combo),"Ambulance Dispatch");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(task_combo),"Police Unit");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(task_combo),"Fire Brigade");
    gtk_combo_box_set_active(GTK_COMBO_BOX(task_combo),0);
    gtk_widget_set_size_request(task_combo,200,-1); gtk_grid_attach(GTK_GRID(grid),task_combo,1,0,1,1);

    priority_combo=gtk_combo_box_text_new();
    const char *pri_opts[]={"1 - Critical (Highest)","2 - High","3 - Medium","4 - Low","5 - Minimal (Lowest)"};
    for (int i=0; i<5; i++) gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(priority_combo),pri_opts[i]);
    gtk_combo_box_set_active(GTK_COMBO_BOX(priority_combo),2);
    gtk_widget_set_size_request(priority_combo,200,-1); gtk_grid_attach(GTK_GRID(grid),priority_combo,1,1,1,1);

    burst_entry=gtk_entry_new(); gtk_entry_set_text(GTK_ENTRY(burst_entry),"10");
    gtk_widget_set_size_request(burst_entry,200,-1); gtk_grid_attach(GTK_GRID(grid),burst_entry,1,2,1,1);
    memory_entry=gtk_entry_new(); gtk_entry_set_text(GTK_ENTRY(memory_entry),"50");
    gtk_widget_set_size_request(memory_entry,200,-1); gtk_grid_attach(GTK_GRID(grid),memory_entry,1,3,1,1);

    gtk_box_pack_start(GTK_BOX(vbox),gtk_separator_new(GTK_ORIENTATION_HORIZONTAL),FALSE,FALSE,5);
    GtkWidget *info=gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(info),"<span size='small' foreground='gray'>Enter task details for the emergency response system</span>");
    gtk_label_set_xalign(GTK_LABEL(info),0.0); gtk_box_pack_start(GTK_BOX(vbox),info,FALSE,FALSE,0);

    GtkWidget *bb=make_button_row(vbox);
    GtkWidget *bc2=gtk_button_new_with_label("Create"), *bx=gtk_button_new_with_label("Cancel");
    gtk_widget_set_size_request(bc2,80,35); gtk_widget_set_size_request(bx,80,35);
    g_signal_connect(bc2,"clicked",G_CALLBACK(on_create_dialog_accept),create_dialog);
    g_signal_connect(bx,"clicked",G_CALLBACK(on_create_dialog_cancel),create_dialog);
    gtk_box_pack_start(GTK_BOX(bb),bc2,FALSE,FALSE,5); gtk_box_pack_start(GTK_BOX(bb),bx,FALSE,FALSE,5);
    gtk_widget_show_all(create_dialog);
}

void onCreateProcess(GtkWidget *w, gpointer d) { show_create_process_dialog(); }

void show_welcome_screen() {
    if (current_screen) gtk_widget_destroy(current_screen);
    current_screen=gtk_box_new(GTK_ORIENTATION_VERTICAL,0);
    GtkWidget *wl=gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(wl),"<span size='x-large' weight='bold'>Welcome to SERC Mini-OS</span>\n\n<span>Select an option from the left menu to begin.</span>");
    gtk_label_set_justify(GTK_LABEL(wl),GTK_JUSTIFY_CENTER);
    gtk_box_pack_start(GTK_BOX(current_screen),wl,TRUE,TRUE,0);
    gtk_container_add(GTK_CONTAINER(content_area),current_screen);
    gtk_widget_show_all(content_area);
}

void show_process_management_screen() {
    if (current_screen) gtk_widget_destroy(current_screen);
    current_screen=gtk_box_new(GTK_ORIENTATION_VERTICAL,5);
    gtk_widget_set_hexpand(current_screen,TRUE); gtk_widget_set_vexpand(current_screen,TRUE);

    GtkWidget *bb=gtk_box_new(GTK_ORIENTATION_HORIZONTAL,10);
    gtk_box_pack_start(GTK_BOX(current_screen),bb,FALSE,FALSE,2);
    struct { const char *lbl; GCallback cb; int w; } btns[]={
        {"Create New Emergency Task",G_CALLBACK(onCreateProcess),180},
        {"Suspend Process",G_CALLBACK(show_suspend_process_dialog),150},
        {"Resume Process",G_CALLBACK(show_resume_process_dialog),150},
        {"Terminate Process",G_CALLBACK(show_terminate_process_dialog),150}
    };
    for (int i=0; i<4; i++) {
        GtkWidget *b=gtk_button_new_with_label(btns[i].lbl);
        gtk_widget_set_size_request(b,btns[i].w,40);
        g_signal_connect(b,"clicked",btns[i].cb,NULL);
        gtk_box_pack_start(GTK_BOX(bb),b,FALSE,FALSE,0);
    }

    GtkWidget *lbl=gtk_label_new(NULL); gtk_label_set_markup(GTK_LABEL(lbl),"<b>Current Processes</b>");
    gtk_label_set_xalign(GTK_LABEL(lbl),0.0); gtk_box_pack_start(GTK_BOX(current_screen),lbl,FALSE,FALSE,10);

    GtkWidget *sw=gtk_scrolled_window_new(NULL,NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(sw),GTK_POLICY_AUTOMATIC,GTK_POLICY_AUTOMATIC);
    gtk_widget_set_vexpand(sw,TRUE); gtk_box_pack_start(GTK_BOX(current_screen),sw,TRUE,TRUE,0);

    process_table_view=gtk_tree_view_new();
    if (!process_list_store) process_list_store=gtk_list_store_new(5,G_TYPE_INT,G_TYPE_STRING,G_TYPE_STRING,G_TYPE_INT,G_TYPE_INT);
    gtk_tree_view_set_model(GTK_TREE_VIEW(process_table_view),GTK_TREE_MODEL(process_list_store));

    struct { const char *t; int col; int w; } cols[]={{"PID",0,60},{"Name",1,180},{"State",2,100},{"Priority",3,80},{"Burst (ms)",4,90}};
    for (int i=0; i<5; i++) {
        GtkCellRenderer *r=gtk_cell_renderer_text_new();
        GtkTreeViewColumn *c=gtk_tree_view_column_new_with_attributes(cols[i].t,r,"text",cols[i].col,NULL);
        gtk_tree_view_column_set_min_width(c,cols[i].w); gtk_tree_view_append_column(GTK_TREE_VIEW(process_table_view),c);
    }
    gtk_container_add(GTK_CONTAINER(sw),process_table_view);
    gtk_container_add(GTK_CONTAINER(content_area),current_screen);
    gtk_widget_show_all(content_area);
}

// ============ MENU BUTTONS ============

void reset_all_buttons() {
    for (int i=0; i<6; i++) gtk_style_context_remove_class(gtk_widget_get_style_context(menu_buttons[i]),"active-button");
}
void set_active_button(GtkWidget *b) { gtk_style_context_add_class(gtk_widget_get_style_context(b),"active-button"); }

void on_process_management_click(GtkWidget *w, gpointer d)  { reset_all_buttons(); set_active_button(w); show_process_management_screen(); }
void on_cpu_scheduling_click(GtkWidget *w, gpointer d)      { reset_all_buttons(); set_active_button(w); show_cpu_scheduling_screen(); }
void on_memory_management_click(GtkWidget *w, gpointer d)   { reset_all_buttons(); set_active_button(w); show_memory_management_screen(); }
void on_deadlock_handling_click(GtkWidget *w, gpointer d)   { reset_all_buttons(); set_active_button(w); show_deadlock_management_screen(); }
void on_system_logs_click(GtkWidget *w, gpointer d)         { reset_all_buttons(); set_active_button(w); show_system_logs_screen(); }
void on_exit_click(GtkWidget *w, gpointer d)                { gtk_main_quit(); }

// ============ MAIN ============

int main(int argc, char *argv[]) {
    gtk_init(&argc, &argv);

    main_window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(main_window), "SERC Mini-OS - Smart Emergency Response Centre");
    gtk_window_set_default_size(GTK_WINDOW(main_window), 1100, 700);
    gtk_window_set_position(GTK_WINDOW(main_window), GTK_WIN_POS_CENTER);
    gtk_window_set_resizable(GTK_WINDOW(main_window), TRUE);
    g_signal_connect(main_window, "destroy", G_CALLBACK(gtk_main_quit), NULL);

    GtkWidget *vbox=gtk_box_new(GTK_ORIENTATION_VERTICAL,0);
    gtk_container_add(GTK_CONTAINER(main_window),vbox);

    GtkWidget *hdr=gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(hdr),"<span size='x-large' weight='bold'>SERC Mini-OS</span>\n<span size='medium'>Smart Emergency Response Centre</span>");
    gtk_label_set_justify(GTK_LABEL(hdr),GTK_JUSTIFY_CENTER);
    gtk_box_pack_start(GTK_BOX(vbox),hdr,FALSE,FALSE,20);
    gtk_box_pack_start(GTK_BOX(vbox),gtk_separator_new(GTK_ORIENTATION_HORIZONTAL),FALSE,FALSE,10);

    GtkWidget *hbox=gtk_box_new(GTK_ORIENTATION_HORIZONTAL,0);
    gtk_box_pack_start(GTK_BOX(vbox),hbox,TRUE,TRUE,0);

    GtkWidget *btn_panel=gtk_frame_new(NULL);
    gtk_frame_set_shadow_type(GTK_FRAME(btn_panel),GTK_SHADOW_ETCHED_IN);
    gtk_widget_set_size_request(btn_panel,220,-1);
    gtk_box_pack_start(GTK_BOX(hbox),btn_panel,FALSE,FALSE,10);

    GtkWidget *btn_box=gtk_box_new(GTK_ORIENTATION_VERTICAL,10);
    gtk_container_add(GTK_CONTAINER(btn_panel),btn_box);
    gtk_container_set_border_width(GTK_CONTAINER(btn_box),10);

    const char *btn_labels[]={"Process Management","CPU Scheduling","Memory Management","Deadlock Handling","System Logs","Exit"};
    GCallback btn_cbs[]={G_CALLBACK(on_process_management_click),G_CALLBACK(on_cpu_scheduling_click),
        G_CALLBACK(on_memory_management_click),G_CALLBACK(on_deadlock_handling_click),
        G_CALLBACK(on_system_logs_click),G_CALLBACK(on_exit_click)};
    for (int i=0; i<6; i++) {
        menu_buttons[i]=gtk_button_new_with_label(btn_labels[i]);
        gtk_widget_set_size_request(menu_buttons[i],180,40);
        g_signal_connect(menu_buttons[i],"clicked",btn_cbs[i],NULL);
        if (i==5) { gtk_box_pack_start(GTK_BOX(btn_box),gtk_label_new(NULL),TRUE,TRUE,0); }
        gtk_box_pack_start(GTK_BOX(btn_box),menu_buttons[i],FALSE,FALSE,5);
    }

    gtk_box_pack_start(GTK_BOX(hbox),gtk_separator_new(GTK_ORIENTATION_VERTICAL),FALSE,FALSE,5);

    GtkWidget *content_panel=gtk_frame_new(NULL);
    gtk_frame_set_shadow_type(GTK_FRAME(content_panel),GTK_SHADOW_IN);
    gtk_box_pack_start(GTK_BOX(hbox),content_panel,TRUE,TRUE,10);
    content_area=gtk_box_new(GTK_ORIENTATION_VERTICAL,0);
    gtk_container_add(GTK_CONTAINER(content_panel),content_area);
    gtk_container_set_border_width(GTK_CONTAINER(content_area),20);
    gtk_widget_set_vexpand(content_area,TRUE);

    show_welcome_screen();

    GtkCssProvider *css=gtk_css_provider_new();
    gtk_css_provider_load_from_data(css,
        "button { border-radius:5px; font-weight:bold; background-color:#f0f0f0; color:black; }"
        "button:hover { background-color:#e0e0e0; }"
        "button.active-button { border-bottom:3px solid #000000; }"
        "frame { margin:5px; background-color:white; }"
        "treeview { background-color:white; color:black; }"
        "treeview:selected { background-color:#e67e22; color:white; }"
        "treeview:selected:focus { background-color:#e67e22; color:white; }"
        "treeview:hover { background-color:#f5f5f5; }"
        "textview { background-color:white; color:black; }"
        "window { background-color:white; }"
        "label { color:black; }"
        "entry { background-color:white; color:black; }", -1, NULL);
    gtk_style_context_add_provider_for_screen(gdk_screen_get_default(),GTK_STYLE_PROVIDER(css),GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);

    gtk_widget_show_all(main_window);
    printf("\n========================================\n"
           "SERC Mini-OS GUI Started\n"
           "Scheduling speed: %d ms per burst unit\n"
           "Execution sequence appears FIRST, then results table\n"
           "Progress updates on the SAME LINE (inline update)\n"
           "No popup after scheduling completes\n"
           "========================================\n\n", SCHEDULING_SPEED_MS);
    gtk_main();
    g_object_unref(css);
    return 0;
}