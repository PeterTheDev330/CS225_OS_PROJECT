#include <gtk/gtk.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <ctype.h>
#include <stdbool.h>
#include <time.h>
#include <unistd.h>

// Forward declarations for button click handlers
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
 
// Memory Management functions
void show_memory_management_screen();
void show_allocate_memory_dialog();
void show_deallocate_memory_dialog();
void show_fragmentation_report();
void refresh_memory_table_display();
void clear_memory_table();

// CPU Scheduling functions
void show_cpu_scheduling_screen();
void run_fcfs_scheduling();
void run_priority_scheduling();
void refresh_ready_processes_display(GtkWidget *treeview);
int get_ready_process_count();

// Deadlock Management functions
void show_deadlock_management_screen();
void show_request_resources_dialog();
void show_release_resources_dialog();
void check_safety_state();
void refresh_resource_table_display();
void refresh_allocation_table_display();
void on_pid_combo_changed(GtkComboBox *combo, gpointer user_data);
void check_and_update_process_state(int pid);

// System Logs functions
void show_system_logs_screen();
void refresh_log_display(GtkWidget *widget, gpointer data);
void clear_log_file();
void export_log_file();
void search_logs(GtkWidget *widget, gpointer data);
void on_export_confirm(GtkWidget *widget, gpointer data);
void log_event_to_file(const char *event);

// Process Management helper functions
int get_process_index(int pid);
int get_process_name(int pid, char *name, int name_size);
int find_process_state(int pid, char *state, int state_size);
void update_process_state_in_table(int pid, const char *new_state);
int is_process_allocated(int pid);
int get_task_type(const char *name);

// Helper function declarations
bool is_valid_integer(const char *str);

// Helper functions for button styling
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

// Scheduler structures
typedef struct {
    int pid;
    char name[30];
    int burstTime;
    int arrivalTime;
    int waitingTime;
    int turnaroundTime;
    int priority;
} SchedulingResult;

// Constants
#define MAX_PROCESSES 10
#define NUM_RESOURCES 5
#define LOG_FILE "serc_log.txt"
#define SCHEDULING_SPEED_MS 500

// Structure to hold callback data
typedef struct {
    GtkWidget *max_entries[NUM_RESOURCES];
    GtkWidget *req_entries[NUM_RESOURCES];
} ResourceEntries;

// Structure for export dialog data
typedef struct {
    GtkWidget *entry;
    GtkWidget *dialog;
} ExportDialogData;

// Memory block structure
typedef struct {
    int block_id;
    int total_size;
    int free_size;
    char status[10];
    int occupied_by_pid;
} MemoryBlock;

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
char *resource_names[] = {"Ambulances", "Medical Kits", "Police Cars", "Radio Channels", "Fire Trucks"};
int total_resources[] = {5, 5, 4, 6, 4};
int available_resources[] = {5, 5, 4, 6, 4};
int maximum_resources[MAX_PROCESSES][NUM_RESOURCES];
int allocation_resources[MAX_PROCESSES][NUM_RESOURCES];
int need_resources[MAX_PROCESSES][NUM_RESOURCES];

// Scheduler result storage
SchedulingResult fcfs_results[MAX_PROCESSES];
SchedulingResult priority_results[MAX_PROCESSES];
int fcfs_result_count = 0;
int priority_result_count = 0;

// Global pointers
GtkWidget *main_window = NULL;
GtkWidget *menu_buttons[6];
GtkWidget *content_area = NULL;
GtkWidget *process_table_view = NULL;
GtkListStore *process_list_store = NULL;
GtkWidget *current_screen = NULL;
int next_pid = 101;

// Memory table widgets
GtkWidget *memory_table_view = NULL;
GtkListStore *memory_list_store = NULL;

// Deadlock table widgets
GtkWidget *resource_table_view = NULL;
GtkListStore *resource_list_store = NULL;
GtkWidget *allocation_table_view = NULL;
GtkListStore *allocation_list_store = NULL;

// System Logs widgets
GtkWidget *log_textview = NULL;
GtkWidget *search_entry = NULL;

// Scheduling screen widgets
GtkWidget *ready_processes_treeview = NULL;
GtkListStore *ready_list_store = NULL;
GtkWidget *results_textview = NULL;
GtkTextBuffer *results_buffer = NULL;

// Global dialog pointers
GtkWidget *create_dialog = NULL;
GtkWidget *task_combo = NULL;
GtkWidget *priority_combo = NULL;
GtkWidget *burst_entry = NULL;
GtkWidget *memory_entry = NULL;

// Helper: Check if string is a valid positive integer
bool is_valid_integer(const char *str) {
    if (str == NULL || strlen(str) == 0) return false;
    for (int i = 0; str[i]; i++) {
        if (!isdigit(str[i])) return false;
    }
    return true;
}

// ============ PROCESS REMOVAL FUNCTIONS ============

// Completely remove a process from all system data structures
void remove_process_completely(int pid) {
    int idx = get_process_index(pid);
    
    // Remove from memory allocation if present
    for (int i = 0; i < memory_block_count; i++) {
        if (memory_blocks[i].occupied_by_pid == pid) {
            memory_blocks[i].free_size = memory_blocks[i].total_size;
            strcpy(memory_blocks[i].status, "FREE");
            memory_blocks[i].occupied_by_pid = -1;
        }
    }
    
    // Release all deadlock resources
    if (idx != -1) {
        for (int i = 0; i < NUM_RESOURCES; i++) {
            if (allocation_resources[idx][i] > 0) {
                available_resources[i] += allocation_resources[idx][i];
                allocation_resources[idx][i] = 0;
            }
            maximum_resources[idx][i] = 0;
            need_resources[idx][i] = 0;
        }
    }
    
    // Remove from UI table
    remove_process_from_table(pid);
    
    // Refresh displays
    refresh_memory_table_display();
    refresh_resource_table_display();
    refresh_allocation_table_display();
    
    if (ready_processes_treeview != NULL && gtk_widget_get_visible(ready_processes_treeview)) {
        refresh_ready_processes_display(ready_processes_treeview);
    }
}

// ============ CPU SCHEDULING FUNCTIONS ============

// Get count of ready processes
int get_ready_process_count() {
    if (process_list_store == NULL) return 0;
    
    int count = 0;
    GtkTreeIter iter;
    gboolean valid = gtk_tree_model_get_iter_first(GTK_TREE_MODEL(process_list_store), &iter);
    
    while (valid) {
        gchar *state = NULL;
        gtk_tree_model_get(GTK_TREE_MODEL(process_list_store), &iter, 2, &state, -1);
        if (state != NULL && strcmp(state, "READY") == 0) {
            count++;
        }
        if (state != NULL) g_free(state);
        valid = gtk_tree_model_iter_next(GTK_TREE_MODEL(process_list_store), &iter);
    }
    return count;
}

// Refresh ready processes display
void refresh_ready_processes_display(GtkWidget *treeview) {
    if (ready_list_store == NULL) {
        ready_list_store = gtk_list_store_new(5, G_TYPE_INT, G_TYPE_STRING, G_TYPE_INT, G_TYPE_INT, G_TYPE_INT);
        gtk_tree_view_set_model(GTK_TREE_VIEW(treeview), GTK_TREE_MODEL(ready_list_store));
    }
    
    gtk_list_store_clear(ready_list_store);
    
    if (process_list_store == NULL) return;
    
    GtkTreeIter iter;
    gboolean valid = gtk_tree_model_get_iter_first(GTK_TREE_MODEL(process_list_store), &iter);
    
    while (valid) {
        int pid;
        gchar *name = NULL;
        gchar *state = NULL;
        int priority;
        int burst;
        
        gtk_tree_model_get(GTK_TREE_MODEL(process_list_store), &iter,
            0, &pid,
            1, &name,
            2, &state,
            3, &priority,
            4, &burst,
            -1
        );

        if (state != NULL && strcmp(state, "READY") == 0 && name != NULL) {
            int memory_required = 0;
            for (int i = 0; i < memory_block_count; i++) {
                if (memory_blocks[i].occupied_by_pid == pid) {
                    memory_required = memory_blocks[i].total_size - memory_blocks[i].free_size;
                    break;
                }
            }
            if (memory_required <= 0) memory_required = 50;
            
            GtkTreeIter row_iter;
            gtk_list_store_append(ready_list_store, &row_iter);
            gtk_list_store_set(ready_list_store, &row_iter,
                0, pid,
                1, name,
                2, priority,
                3, burst,
                4, memory_required,
                -1
            );
        }
        
        if (name != NULL) g_free(name);
        if (state != NULL) g_free(state);
        
        valid = gtk_tree_model_iter_next(GTK_TREE_MODEL(process_list_store), &iter);
    }
}

// Helper function to process events during scheduling simulation
void process_pending_events() {
    while (gtk_events_pending()) {
        gtk_main_iteration();
    }
}

// Helper function to simulate burst time with visual feedback on the same line
void simulate_process_execution_inline(int pid, const char *name, int burst_time, GtkTextView *log_view) {
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(log_view);
    GtkTextIter iter;
    GtkTextMark *progress_mark;
    
    // Insert an empty line with a placeholder
    gtk_text_buffer_get_end_iter(buffer, &iter);
    gtk_text_buffer_insert(buffer, &iter, "\n", -1);
    
    // Create a mark at the end of the buffer
    gtk_text_buffer_get_end_iter(buffer, &iter);
    progress_mark = gtk_text_buffer_create_mark(buffer, NULL, &iter, TRUE);
    
    for (int elapsed = 1; elapsed <= burst_time; elapsed++) {
        char progress_msg[200];
        snprintf(progress_msg, sizeof(progress_msg), 
            "[CPU] Executing PID %d (%s): %d/%d ms", 
            pid, name, elapsed, burst_time);
        
        // Get the position of the mark
        gtk_text_buffer_get_iter_at_mark(buffer, &iter, progress_mark);
        
        // Delete the old content at this position
        GtkTextIter end_iter = iter;
        gtk_text_iter_forward_to_line_end(&end_iter);
        gtk_text_buffer_delete(buffer, &iter, &end_iter);
        
        // Insert the new progress message
        gtk_text_buffer_insert(buffer, &iter, progress_msg, -1);
        
        // Force UI update
        process_pending_events();
        
        // Sleep to simulate execution
        usleep(SCHEDULING_SPEED_MS * 1000);
    }
    
    // Delete the progress mark
    gtk_text_buffer_delete_mark(buffer, progress_mark);
    
    // Add a newline after completion
    gtk_text_buffer_get_end_iter(buffer, &iter);
    gtk_text_buffer_insert(buffer, &iter, "\n", -1);
}

// Run FCFS Scheduling - EXECUTION SEQUENCE FIRST, THEN RESULTS TABLE
void run_fcfs_scheduling() {
    int ready_count = get_ready_process_count();
    
    if (ready_count == 0) {
        show_error_dialog("No READY processes available for scheduling.\nPlease create processes and allocate memory/resources to make them READY.");
        return;
    }
    
    log_event_to_file("FCFS Scheduling started");
    
    typedef struct {
        int pid;
        char name[30];
        int burstTime;
        int arrivalTime;
        int priority;
    } ReadyProcess;
    
    ReadyProcess ready_proc[MAX_PROCESSES];
    int count = 0;
    
    GtkTreeIter iter;
    gboolean valid = gtk_tree_model_get_iter_first(GTK_TREE_MODEL(process_list_store), &iter);
    
    while (valid && count < MAX_PROCESSES) {
        gchar *name = NULL;
        gchar *state = NULL;
        gtk_tree_model_get(GTK_TREE_MODEL(process_list_store), &iter,
            0, &ready_proc[count].pid,
            1, &name,
            2, &state,
            3, &ready_proc[count].priority,
            4, &ready_proc[count].burstTime,
            -1
        );
        
        if (state != NULL && strcmp(state, "READY") == 0 && name != NULL) {
            strncpy(ready_proc[count].name, name, 29);
            ready_proc[count].name[29] = '\0';
            ready_proc[count].arrivalTime = count;
            count++;
        }
        
        if (name != NULL) g_free(name);
        if (state != NULL) g_free(state);
        valid = gtk_tree_model_iter_next(GTK_TREE_MODEL(process_list_store), &iter);
    }
    
    // Sort by arrival time
    for (int i = 0; i < count - 1; i++) {
        for (int j = 0; j < count - i - 1; j++) {
            if (ready_proc[j].arrivalTime > ready_proc[j + 1].arrivalTime) {
                ReadyProcess temp = ready_proc[j];
                ready_proc[j] = ready_proc[j + 1];
                ready_proc[j + 1] = temp;
            }
        }
    }
    
    GtkTextView *log_view = NULL;
    if (results_textview != NULL && GTK_IS_TEXT_VIEW(results_textview)) {
        log_view = GTK_TEXT_VIEW(results_textview);
    }
    
    if (results_buffer != NULL) {
        gtk_text_buffer_set_text(results_buffer, "", -1);
    }
    
    GtkTextIter result_iter;
    
    // STEP 1: Show execution sequence header
    if (results_buffer != NULL) {
        gtk_text_buffer_get_end_iter(results_buffer, &result_iter);
        char exec_header[500];
        snprintf(exec_header, sizeof(exec_header),
            "================================================================================\n"
            "                      FCFS SCHEDULING - EXECUTION SEQUENCE\n"
            "================================================================================\n\n");
        gtk_text_buffer_insert(results_buffer, &result_iter, exec_header, -1);
    }
    
    int current_time = 0;
    float total_waiting = 0;
    float total_turnaround = 0;
    
    // STEP 2: Run execution sequence with real-time counting on same line
    for (int i = 0; i < count; i++) {
        process_pending_events();
        
        if (log_view != NULL) {
            GtkTextBuffer *buffer = gtk_text_view_get_buffer(log_view);
            GtkTextIter iter;
            char start_msg[200];
            snprintf(start_msg, sizeof(start_msg),
                     ">>> Starting PID %d (%s) (Burst: %d ms) <<<",
                     ready_proc[i].pid, ready_proc[i].name, ready_proc[i].burstTime);
            gtk_text_buffer_get_end_iter(buffer, &iter);
            gtk_text_buffer_insert(buffer, &iter, start_msg, -1);
            
            // Add newline for the next line
            gtk_text_buffer_get_end_iter(buffer, &iter);
            gtk_text_buffer_insert(buffer, &iter, "\n", -1);
            
            process_pending_events();
            
            // Simulate execution with inline progress (updates the same line)
            simulate_process_execution_inline(ready_proc[i].pid, ready_proc[i].name, 
                                               ready_proc[i].burstTime, log_view);
        } else {
            usleep(ready_proc[i].burstTime * SCHEDULING_SPEED_MS * 1000);
        }
        
        int waiting_time = current_time - ready_proc[i].arrivalTime;
        if (waiting_time < 0) waiting_time = 0;
        int turnaround_time = waiting_time + ready_proc[i].burstTime;
        
        fcfs_results[i].pid = ready_proc[i].pid;
        strncpy(fcfs_results[i].name, ready_proc[i].name, 29);
        fcfs_results[i].burstTime = ready_proc[i].burstTime;
        fcfs_results[i].waitingTime = waiting_time;
        fcfs_results[i].turnaroundTime = turnaround_time;
        
        total_waiting += waiting_time;
        total_turnaround += turnaround_time;
        
        if (log_view != NULL) {
            GtkTextBuffer *buffer = gtk_text_view_get_buffer(log_view);
            GtkTextIter iter;
            char complete_msg[150];
            snprintf(complete_msg, sizeof(complete_msg),
                     ">>> PID %d (%s) Completed - Wait: %d ms, Turnaround: %d ms <<<",
                     ready_proc[i].pid, ready_proc[i].name, waiting_time, turnaround_time);
            gtk_text_buffer_get_end_iter(buffer, &iter);
            gtk_text_buffer_insert(buffer, &iter, complete_msg, -1);
            
            // Add double newline after completion
            gtk_text_buffer_get_end_iter(buffer, &iter);
            gtk_text_buffer_insert(buffer, &iter, "\n\n", -1);
            
            process_pending_events();
        }
        
        current_time += ready_proc[i].burstTime;
        
        char log_entry[200];
        sprintf(log_entry, "FCFS Scheduling: Process %d (%s) completed - Wait: %d ms, Turnaround: %d ms",
                ready_proc[i].pid, ready_proc[i].name, waiting_time, turnaround_time);
        log_event_to_file(log_entry);
        
        // COMPLETELY REMOVE THE PROCESS AFTER EXECUTION
        remove_process_completely(ready_proc[i].pid);
        process_pending_events();
    }
    
    // Refresh displays after all processes removed
    refresh_memory_table_display();
    refresh_resource_table_display();
    refresh_allocation_table_display();
    refresh_ready_processes_display(ready_processes_treeview);
    
    float avg_waiting = (count > 0) ? total_waiting / count : 0;
    float avg_turnaround = (count > 0) ? total_turnaround / count : 0;
    float cpu_util = 100.0;
    
    // STEP 3: Show results table AFTER execution
    if (results_buffer != NULL) {
        gtk_text_buffer_get_end_iter(results_buffer, &result_iter);
        
        char header[500];
        snprintf(header, sizeof(header),
            "\n\n================================================================================\n"
            "                         FCFS SCHEDULING RESULTS\n"
            "================================================================================\n\n"
            "PID     Name                    Burst(ms)   Wait(ms)    Turnaround(ms)\n"
            "------- ----------------------- ----------- ----------- --------------\n");
        gtk_text_buffer_insert(results_buffer, &result_iter, header, -1);
        
        for (int i = 0; i < count; i++) {
            char line[150];
            snprintf(line, sizeof(line), "%-7d %-23s %-11d %-11d %d\n",
                     fcfs_results[i].pid, fcfs_results[i].name,
                     fcfs_results[i].burstTime, fcfs_results[i].waitingTime, fcfs_results[i].turnaroundTime);
            gtk_text_buffer_insert(results_buffer, &result_iter, line, -1);
        }
        
        char summary[300];
        snprintf(summary, sizeof(summary),
            "\n================================================================================\n"
            "Average Waiting Time: %.2f ms\n"
            "Average Turnaround Time: %.2f ms\n"
            "CPU Utilization: %.2f%%\n"
            "================================================================================\n",
            avg_waiting, avg_turnaround, cpu_util);
        gtk_text_buffer_insert(results_buffer, &result_iter, summary, -1);
    }
    
    char log_summary[200];
    sprintf(log_summary, "FCFS Scheduling completed - Avg Wait: %.2f ms, Avg Turnaround: %.2f ms, CPU Util: %.2f%%",
            avg_waiting, avg_turnaround, cpu_util);
    log_event_to_file(log_summary);
    
    if (results_buffer != NULL) {
        GtkTextIter end_iter;
        gtk_text_buffer_get_end_iter(results_buffer, &end_iter);
        gtk_text_view_scroll_to_iter(GTK_TEXT_VIEW(results_textview), &end_iter, 0.0, FALSE, 0, 0);
    }
}

// Run Priority Scheduling - EXECUTION SEQUENCE FIRST, THEN RESULTS TABLE
void run_priority_scheduling() {
    int ready_count = get_ready_process_count();
    
    if (ready_count == 0) {
        show_error_dialog("No READY processes available for scheduling.\nPlease create processes and allocate memory/resources to make them READY.");
        return;
    }
    
    log_event_to_file("Priority Scheduling started");
    
    typedef struct {
        int pid;
        char name[30];
        int burstTime;
        int arrivalTime;
        int priority;
    } ReadyProcess;
    
    ReadyProcess ready_proc[MAX_PROCESSES];
    int count = 0;
    
    GtkTreeIter iter;
    gboolean valid = gtk_tree_model_get_iter_first(GTK_TREE_MODEL(process_list_store), &iter);
    
    while (valid && count < MAX_PROCESSES) {
        gchar *name = NULL;
        gchar *state = NULL;
        gtk_tree_model_get(GTK_TREE_MODEL(process_list_store), &iter,
                           0, &ready_proc[count].pid,
                           1, &name,
                           2, &state,
                           3, &ready_proc[count].priority,
                           4, &ready_proc[count].burstTime,
                           -1);
        
        if (state != NULL && strcmp(state, "READY") == 0 && name != NULL) {
            strncpy(ready_proc[count].name, name, 29);
            ready_proc[count].name[29] = '\0';
            ready_proc[count].arrivalTime = count;
            count++;
        }
        
        if (name != NULL) g_free(name);
        if (state != NULL) g_free(state);
        valid = gtk_tree_model_iter_next(GTK_TREE_MODEL(process_list_store), &iter);
    }
    
    // Sort by priority (1 = highest)
    for (int i = 0; i < count - 1; i++) {
        for (int j = 0; j < count - i - 1; j++) {
            if (ready_proc[j].priority > ready_proc[j + 1].priority) {
                ReadyProcess temp = ready_proc[j];
                ready_proc[j] = ready_proc[j + 1];
                ready_proc[j + 1] = temp;
            }
        }
    }
    
    GtkTextView *log_view = NULL;
    if (results_textview != NULL && GTK_IS_TEXT_VIEW(results_textview)) {
        log_view = GTK_TEXT_VIEW(results_textview);
    }
    
    if (results_buffer != NULL) {
        gtk_text_buffer_set_text(results_buffer, "", -1);
    }
    
    GtkTextIter result_iter;
    
    // STEP 1: Show execution sequence header
    if (results_buffer != NULL) {
        gtk_text_buffer_get_end_iter(results_buffer, &result_iter);
        char exec_header[500];
        snprintf(exec_header, sizeof(exec_header),
            "================================================================================\n"
            "                    PRIORITY SCHEDULING - EXECUTION SEQUENCE\n"
            "================================================================================\n\n");
        gtk_text_buffer_insert(results_buffer, &result_iter, exec_header, -1);
    }
    
    int current_time = 0;
    float total_waiting = 0;
    float total_turnaround = 0;
    
    // STEP 2: Run execution sequence with real-time counting on same line
    for (int i = 0; i < count; i++) {
        process_pending_events();
        
        if (log_view != NULL) {
            GtkTextBuffer *buffer = gtk_text_view_get_buffer(log_view);
            GtkTextIter iter;
            char start_msg[200];
            snprintf(start_msg, sizeof(start_msg),
                     ">>> Starting PID %d (%s) (Priority: %d, Burst: %d ms) <<<",
                     ready_proc[i].pid, ready_proc[i].name, ready_proc[i].priority, ready_proc[i].burstTime);
            gtk_text_buffer_get_end_iter(buffer, &iter);
            gtk_text_buffer_insert(buffer, &iter, start_msg, -1);
            
            // Add newline for the next line
            gtk_text_buffer_get_end_iter(buffer, &iter);
            gtk_text_buffer_insert(buffer, &iter, "\n", -1);
            
            process_pending_events();
            
            // Simulate execution with inline progress (updates the same line)
            simulate_process_execution_inline(ready_proc[i].pid, ready_proc[i].name, 
                                               ready_proc[i].burstTime, log_view);
        } else {
            usleep(ready_proc[i].burstTime * SCHEDULING_SPEED_MS * 1000);
        }
        
        int waiting_time = current_time - ready_proc[i].arrivalTime;
        if (waiting_time < 0) waiting_time = 0;
        int turnaround_time = waiting_time + ready_proc[i].burstTime;
        
        priority_results[i].pid = ready_proc[i].pid;
        strncpy(priority_results[i].name, ready_proc[i].name, 29);
        priority_results[i].burstTime = ready_proc[i].burstTime;
        priority_results[i].waitingTime = waiting_time;
        priority_results[i].turnaroundTime = turnaround_time;
        
        total_waiting += waiting_time;
        total_turnaround += turnaround_time;
        
        if (log_view != NULL) {
            GtkTextBuffer *buffer = gtk_text_view_get_buffer(log_view);
            GtkTextIter iter;
            char complete_msg[150];
            snprintf(complete_msg, sizeof(complete_msg),
                     ">>> PID %d (%s) Completed - Wait: %d ms, Turnaround: %d ms <<<",
                     ready_proc[i].pid, ready_proc[i].name, waiting_time, turnaround_time);
            gtk_text_buffer_get_end_iter(buffer, &iter);
            gtk_text_buffer_insert(buffer, &iter, complete_msg, -1);
            
            // Add double newline after completion
            gtk_text_buffer_get_end_iter(buffer, &iter);
            gtk_text_buffer_insert(buffer, &iter, "\n\n", -1);
            
            process_pending_events();
        }
        
        current_time += ready_proc[i].burstTime;
        
        char log_entry[200];
        sprintf(log_entry, "Priority Scheduling: Process %d (%s) (Priority %d) completed - Wait: %d ms, Turnaround: %d ms",
                ready_proc[i].pid, ready_proc[i].name, ready_proc[i].priority, waiting_time, turnaround_time);
        log_event_to_file(log_entry);
        
        // COMPLETELY REMOVE THE PROCESS AFTER EXECUTION
        remove_process_completely(ready_proc[i].pid);
        process_pending_events();
    }
    
    // Refresh displays after all processes removed
    refresh_memory_table_display();
    refresh_resource_table_display();
    refresh_allocation_table_display();
    refresh_ready_processes_display(ready_processes_treeview);
    
    float avg_waiting = (count > 0) ? total_waiting / count : 0;
    float avg_turnaround = (count > 0) ? total_turnaround / count : 0;
    float cpu_util = 100.0;
    
    // STEP 3: Show results table AFTER execution
    if (results_buffer != NULL) {
        gtk_text_buffer_get_end_iter(results_buffer, &result_iter);
        
        char header[500];
        snprintf(header, sizeof(header),
            "\n\n================================================================================\n"
            "                      PRIORITY SCHEDULING RESULTS\n"
            "================================================================================\n\n"
            "PID     Name                    Priority   Burst(ms)   Wait(ms)    Turnaround(ms)\n"
            "------- ----------------------- ---------- ----------- ----------- --------------\n");
        gtk_text_buffer_insert(results_buffer, &result_iter, header, -1);
        
        for (int i = 0; i < count; i++) {
            char line[150];
            snprintf(line, sizeof(line), "%-7d %-23s %-10d %-11d %-11d %d\n",
                     priority_results[i].pid, priority_results[i].name, ready_proc[i].priority,
                     priority_results[i].burstTime, priority_results[i].waitingTime, priority_results[i].turnaroundTime);
            gtk_text_buffer_insert(results_buffer, &result_iter, line, -1);
        }
        
        char summary[300];
        snprintf(summary, sizeof(summary),
            "\n================================================================================\n"
            "Average Waiting Time: %.2f ms\n"
            "Average Turnaround Time: %.2f ms\n"
            "CPU Utilization: %.2f%%\n"
            "================================================================================\n",
            avg_waiting, avg_turnaround, cpu_util);
        gtk_text_buffer_insert(results_buffer, &result_iter, summary, -1);
    }
    
    char log_summary[200];
    sprintf(log_summary, "Priority Scheduling completed - Avg Wait: %.2f ms, Avg Turnaround: %.2f ms, CPU Util: %.2f%%",
            avg_waiting, avg_turnaround, cpu_util);
    log_event_to_file(log_summary);
    
    if (results_buffer != NULL) {
        GtkTextIter end_iter;
        gtk_text_buffer_get_end_iter(results_buffer, &end_iter);
        gtk_text_view_scroll_to_iter(GTK_TEXT_VIEW(results_textview), &end_iter, 0.0, FALSE, 0, 0);
    }
}

// Show CPU Scheduling Screen
void show_cpu_scheduling_screen() {
    if (current_screen != NULL) {
        gtk_widget_destroy(current_screen);
    }
    
    current_screen = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_widget_set_hexpand(current_screen, TRUE);
    gtk_widget_set_vexpand(current_screen, TRUE);
    gtk_container_set_border_width(GTK_CONTAINER(current_screen), 10);
    
    GtkWidget *title_label = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(title_label), "<span size='x-large' weight='bold'>CPU Scheduling</span>");
    gtk_label_set_xalign(GTK_LABEL(title_label), 0.0);
    gtk_box_pack_start(GTK_BOX(current_screen), title_label, FALSE, FALSE, 10);
    
    GtkWidget *ready_frame = gtk_frame_new("READY PROCESSES (Available for Scheduling)");
    gtk_box_pack_start(GTK_BOX(current_screen), ready_frame, FALSE, FALSE, 10);
    
    GtkWidget *ready_scrolled = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(ready_scrolled), 
                                   GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_size_request(ready_scrolled, -1, 150);
    gtk_container_add(GTK_CONTAINER(ready_frame), ready_scrolled);
    
    ready_processes_treeview = gtk_tree_view_new();
    ready_list_store = gtk_list_store_new(5, G_TYPE_INT, G_TYPE_STRING, G_TYPE_INT, G_TYPE_INT, G_TYPE_INT);
    gtk_tree_view_set_model(GTK_TREE_VIEW(ready_processes_treeview), GTK_TREE_MODEL(ready_list_store));
    
    GtkCellRenderer *renderer;
    GtkTreeViewColumn *column;
    
    renderer = gtk_cell_renderer_text_new();
    column = gtk_tree_view_column_new_with_attributes("PID", renderer, "text", 0, NULL);
    gtk_tree_view_column_set_min_width(column, 60);
    gtk_tree_view_append_column(GTK_TREE_VIEW(ready_processes_treeview), column);
    
    renderer = gtk_cell_renderer_text_new();
    column = gtk_tree_view_column_new_with_attributes("Name", renderer, "text", 1, NULL);
    gtk_tree_view_column_set_min_width(column, 200);
    gtk_tree_view_append_column(GTK_TREE_VIEW(ready_processes_treeview), column);
    
    renderer = gtk_cell_renderer_text_new();
    column = gtk_tree_view_column_new_with_attributes("Priority", renderer, "text", 2, NULL);
    gtk_tree_view_column_set_min_width(column, 80);
    gtk_tree_view_append_column(GTK_TREE_VIEW(ready_processes_treeview), column);
    
    renderer = gtk_cell_renderer_text_new();
    column = gtk_tree_view_column_new_with_attributes("Burst Time (ms)", renderer, "text", 3, NULL);
    gtk_tree_view_column_set_min_width(column, 100);
    gtk_tree_view_append_column(GTK_TREE_VIEW(ready_processes_treeview), column);
    
    renderer = gtk_cell_renderer_text_new();
    column = gtk_tree_view_column_new_with_attributes("Memory (KB)", renderer, "text", 4, NULL);
    gtk_tree_view_column_set_min_width(column, 90);
    gtk_tree_view_append_column(GTK_TREE_VIEW(ready_processes_treeview), column);
    
    gtk_container_add(GTK_CONTAINER(ready_scrolled), ready_processes_treeview);
    
    GtkWidget *button_frame = gtk_frame_new("SCHEDULING ALGORITHMS");
    gtk_box_pack_start(GTK_BOX(current_screen), button_frame, FALSE, FALSE, 10);
    
    GtkWidget *button_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 20);
    gtk_container_set_border_width(GTK_CONTAINER(button_box), 15);
    gtk_container_add(GTK_CONTAINER(button_frame), button_box);
    
    GtkWidget *btn_fcfs = gtk_button_new_with_label("Run FCFS Scheduling");
    GtkWidget *btn_priority = gtk_button_new_with_label("Run Priority Scheduling");
    
    gtk_widget_set_size_request(btn_fcfs, 200, 45);
    gtk_widget_set_size_request(btn_priority, 200, 45);
    
    gtk_box_pack_start(GTK_BOX(button_box), btn_fcfs, FALSE, FALSE, 5);
    gtk_box_pack_start(GTK_BOX(button_box), btn_priority, FALSE, FALSE, 5);
    
    GtkWidget *results_frame = gtk_frame_new("SCHEDULING RESULTS (Execution Sequence + Results Table)");
    gtk_box_pack_start(GTK_BOX(current_screen), results_frame, TRUE, TRUE, 10);
    
    GtkWidget *results_scrolled = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(results_scrolled), 
                                   GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_container_add(GTK_CONTAINER(results_frame), results_scrolled);
    
    results_textview = gtk_text_view_new();
    results_buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(results_textview));
    gtk_text_view_set_editable(GTK_TEXT_VIEW(results_textview), FALSE);
    gtk_text_view_set_cursor_visible(GTK_TEXT_VIEW(results_textview), FALSE);
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(results_textview), GTK_WRAP_WORD);
    
    GtkCssProvider *css_provider_results = gtk_css_provider_new();
    gtk_css_provider_load_from_data(css_provider_results, 
        "textview { font-family: 'Courier New', monospace; font-size: 9pt; background-color: white; color: black; }", -1, NULL);
    GtkStyleContext *style_context_results = gtk_widget_get_style_context(results_textview);
    gtk_style_context_add_provider(style_context_results, GTK_STYLE_PROVIDER(css_provider_results), 
                                   GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    g_object_unref(css_provider_results);
    
    gtk_container_add(GTK_CONTAINER(results_scrolled), results_textview);
    
    g_signal_connect(btn_fcfs, "clicked", G_CALLBACK(run_fcfs_scheduling), NULL);
    g_signal_connect(btn_priority, "clicked", G_CALLBACK(run_priority_scheduling), NULL);
    
    refresh_ready_processes_display(ready_processes_treeview);
    
    gtk_container_add(GTK_CONTAINER(content_area), current_screen);
    gtk_widget_show_all(content_area);
}

// ============ END CPU SCHEDULING FUNCTIONS ============

// ============ LOGGING FUNCTIONS ============

// Write event to log file
void log_event_to_file(const char *event) {
    FILE *log_file = fopen(LOG_FILE, "a");
    if (log_file == NULL) {
        return;
    }
    
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    char timestamp[30];
    strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", t);
    
    fprintf(log_file, "[%s] %s\n", timestamp, event);
    fclose(log_file);
}

// Show error dialog with formatting
void show_error_dialog(const char *error_message, ...) {
    va_list args;
    va_start(args, error_message);
    char buffer[512];
    vsnprintf(buffer, sizeof(buffer), error_message, args);
    va_end(args);
    
    GtkWidget *error_dialog;
    error_dialog = gtk_message_dialog_new(GTK_WINDOW(main_window),
                                          GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
                                          GTK_MESSAGE_ERROR,
                                          GTK_BUTTONS_OK,
                                          "%s", buffer);
    gtk_window_set_title(GTK_WINDOW(error_dialog), "Error");
    gtk_dialog_run(GTK_DIALOG(error_dialog));
    gtk_widget_destroy(error_dialog);
}

// Show info dialog with formatting
void show_info_dialog(const char *message, ...) {
    va_list args;
    va_start(args, message);
    char buffer[512];
    vsnprintf(buffer, sizeof(buffer), message, args);
    va_end(args);
    
    GtkWidget *info_dialog;
    info_dialog = gtk_message_dialog_new(GTK_WINDOW(main_window),
                                         GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
                                         GTK_MESSAGE_INFO,
                                         GTK_BUTTONS_OK,
                                         "%s", buffer);
    gtk_window_set_title(GTK_WINDOW(info_dialog), "Information");
    gtk_dialog_run(GTK_DIALOG(info_dialog));
    gtk_widget_destroy(info_dialog);
}

// Update process state in table
void update_process_state_in_table(int pid, const char *new_state) {
    if (process_list_store == NULL) return;
    
    GtkTreeIter iter;
    gboolean valid = gtk_tree_model_get_iter_first(GTK_TREE_MODEL(process_list_store), &iter);
    
    while (valid) {
        int current_pid;
        gtk_tree_model_get(GTK_TREE_MODEL(process_list_store), &iter, 0, &current_pid, -1);
        
        if (current_pid == pid) {
            gtk_list_store_set(process_list_store, &iter, 2, new_state, -1);
            break;
        }
        valid = gtk_tree_model_iter_next(GTK_TREE_MODEL(process_list_store), &iter);
    }
}

// Remove process from table
void remove_process_from_table(int pid) {
    if (process_list_store == NULL) return;
    
    GtkTreeIter iter;
    gboolean valid = gtk_tree_model_get_iter_first(GTK_TREE_MODEL(process_list_store), &iter);
    
    while (valid) {
        int current_pid;
        gtk_tree_model_get(GTK_TREE_MODEL(process_list_store), &iter, 0, &current_pid, -1);
        
        if (current_pid == pid) {
            gtk_list_store_remove(process_list_store, &iter);
            break;
        }
        valid = gtk_tree_model_iter_next(GTK_TREE_MODEL(process_list_store), &iter);
    }
}

// Get process name by PID
int get_process_name(int pid, char *name, int name_size) {
    if (process_list_store == NULL) return 0;
    
    GtkTreeIter iter;
    gboolean valid = gtk_tree_model_get_iter_first(GTK_TREE_MODEL(process_list_store), &iter);
    
    while (valid) {
        int current_pid;
        gchar *current_name = NULL;
        gtk_tree_model_get(GTK_TREE_MODEL(process_list_store), &iter,
                           0, &current_pid,
                           1, &current_name,
                           -1);
        
        if (current_pid == pid && current_name != NULL) {
            strncpy(name, current_name, name_size - 1);
            name[name_size - 1] = '\0';
            g_free(current_name);
            return 1;
        }
        if (current_name != NULL) g_free(current_name);
        valid = gtk_tree_model_iter_next(GTK_TREE_MODEL(process_list_store), &iter);
    }
    return 0;
}

// Get process memory requirement by PID
int get_process_memory_requirement(int pid) {
    if (process_list_store == NULL) return 0;
    
    GtkTreeIter iter;
    gboolean valid = gtk_tree_model_get_iter_first(GTK_TREE_MODEL(process_list_store), &iter);
    
    while (valid) {
        int current_pid;
        int memory;
        gtk_tree_model_get(GTK_TREE_MODEL(process_list_store), &iter, 0, &current_pid, 4, &memory, -1);
        
        if (current_pid == pid) {
            return memory;
        }
        valid = gtk_tree_model_iter_next(GTK_TREE_MODEL(process_list_store), &iter);
    }
    return 0;
}

// Add a new process to the table
void add_process_to_table(int pid, const char *name, const char *state, int priority, int burstTime) {
    if (process_list_store == NULL) return;
    GtkTreeIter iter;
    gtk_list_store_append(process_list_store, &iter);
    gtk_list_store_set(process_list_store, &iter,
                       0, pid,
                       1, name,
                       2, state,
                       3, priority,
                       4, burstTime,
                       -1);
    
    if (ready_processes_treeview != NULL && gtk_widget_get_visible(ready_processes_treeview)) {
        refresh_ready_processes_display(ready_processes_treeview);
    }
}

// ============ DEADLOCK MANAGEMENT FUNCTIONS ============

// Refresh resource table display
void refresh_resource_table_display() {
    if (resource_list_store == NULL) return;
    
    gtk_list_store_clear(resource_list_store);
    
    for (int i = 0; i < NUM_RESOURCES; i++) {
        int used = total_resources[i] - available_resources[i];
        if (used < 0) used = 0;
        if (available_resources[i] < 0) available_resources[i] = 0;
        
        GtkTreeIter iter;
        gtk_list_store_append(resource_list_store, &iter);
        gtk_list_store_set(resource_list_store, &iter,
                           0, resource_names[i],
                           1, available_resources[i],
                           2, total_resources[i],
                           3, used,
                           -1);
    }
}

// Refresh allocation table display
void refresh_allocation_table_display() {
    if (allocation_list_store == NULL) return;
    
    gtk_list_store_clear(allocation_list_store);
    
    GtkTreeIter iter;
    gboolean valid = gtk_tree_model_get_iter_first(GTK_TREE_MODEL(process_list_store), &iter);
    int idx = 0;
    
    while (valid) {
        int pid;
        gchar *name = NULL;
        gtk_tree_model_get(GTK_TREE_MODEL(process_list_store), &iter, 0, &pid, 1, &name, -1);
        
        int has_allocation = 0;
        for (int i = 0; i < NUM_RESOURCES; i++) {
            if (allocation_resources[idx][i] > 0) {
                has_allocation = 1;
                break;
            }
        }
        
        if (has_allocation && name != NULL) {
            GtkTreeIter alloc_iter;
            gtk_list_store_append(allocation_list_store, &alloc_iter);
            gtk_list_store_set(allocation_list_store, &alloc_iter,
                               0, pid,
                               1, name,
                               2, allocation_resources[idx][0],
                               3, allocation_resources[idx][1],
                               4, allocation_resources[idx][2],
                               5, allocation_resources[idx][3],
                               6, allocation_resources[idx][4],
                               -1);
        }
        
        if (name != NULL) g_free(name);
        idx++;
        valid = gtk_tree_model_iter_next(GTK_TREE_MODEL(process_list_store), &iter);
    }
}

// Check if system is in safe state (Banker's Algorithm)
int is_safe_state() {
    int work[NUM_RESOURCES];
    int finish[MAX_PROCESSES];
    
    for (int i = 0; i < NUM_RESOURCES; i++) {
        work[i] = available_resources[i];
        if (work[i] < 0) work[i] = 0;
    }
    for (int i = 0; i < MAX_PROCESSES; i++) {
        finish[i] = 0;
    }
    
    int safe_sequence[MAX_PROCESSES];
    int safe_count = 0;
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
                int can_finish = 1;
                for (int i = 0; i < NUM_RESOURCES; i++) {
                    if (need_resources[idx][i] > work[i]) {
                        can_finish = 0;
                        break;
                    }
                }
                if (can_finish) {
                    for (int i = 0; i < NUM_RESOURCES; i++) {
                        work[i] += allocation_resources[idx][i];
                    }
                    finish[idx] = 1;
                    safe_sequence[safe_count++] = idx;
                    found = 1;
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
        if (strcmp(state, "TERMINATED") != 0 && !finish[idx]) {
            return 0;
        }
        idx++;
        valid = gtk_tree_model_iter_next(GTK_TREE_MODEL(process_list_store), &iter);
    }
    return 1;
}

// Check safety state and display result
void check_safety_state() {
    if (is_safe_state()) {
        show_info_dialog("System is in a SAFE STATE\nNo deadlock detected.");
        log_event_to_file("System safety check: SAFE STATE");
    } else {
        show_error_dialog("System is in an UNSAFE STATE\nDeadlock may occur!");
        log_event_to_file("System safety check: UNSAFE STATE - Deadlock may occur");
    }
}

// Helper function to enable/disable resource entries based on task type
void on_pid_combo_changed(GtkComboBox *combo, gpointer user_data) {
    ResourceEntries *entries = (ResourceEntries *)user_data;
    if (!entries) return;
    
    const char *pid_text = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(combo));
    if (pid_text == NULL) return;
    
    int pid;
    sscanf(pid_text, "%d", &pid);
    
    char process_name[30];
    if (!get_process_name(pid, process_name, sizeof(process_name))) return;
    
    int task_type = get_task_type(process_name);
    
    int relevant[NUM_RESOURCES] = {0};
    if (task_type == 0) {
        relevant[0] = 1; relevant[1] = 1;
    } else if (task_type == 1) {
        relevant[2] = 1; relevant[3] = 1;
    } else if (task_type == 2) {
        relevant[4] = 1;
    }
    
    for (int i = 0; i < NUM_RESOURCES; i++) {
        gtk_widget_set_sensitive(entries->max_entries[i], relevant[i]);
        gtk_widget_set_sensitive(entries->req_entries[i], relevant[i]);
        
        if (!relevant[i]) {
            gtk_entry_set_text(GTK_ENTRY(entries->max_entries[i]), "");
            gtk_entry_set_text(GTK_ENTRY(entries->req_entries[i]), "");
            gtk_entry_set_placeholder_text(GTK_ENTRY(entries->max_entries[i]), "Not applicable");
            gtk_entry_set_placeholder_text(GTK_ENTRY(entries->req_entries[i]), "Not applicable");
        } else {
            gtk_entry_set_placeholder_text(GTK_ENTRY(entries->max_entries[i]), "0");
            gtk_entry_set_placeholder_text(GTK_ENTRY(entries->req_entries[i]), "0");
        }
    }
}

// Request resources with validation
void do_request_resources(GtkWidget *widget, gpointer data) {
    GtkWidget *dialog = GTK_WIDGET(data);
    GtkWidget *pid_combo = GTK_WIDGET(g_object_get_data(G_OBJECT(dialog), "pid_combo"));
    GtkWidget *max_entries[NUM_RESOURCES];
    GtkWidget *req_entries[NUM_RESOURCES];
    
    for (int i = 0; i < NUM_RESOURCES; i++) {
        char name[50];
        sprintf(name, "max_entry_%d", i);
        max_entries[i] = GTK_WIDGET(g_object_get_data(G_OBJECT(dialog), name));
        sprintf(name, "req_entry_%d", i);
        req_entries[i] = GTK_WIDGET(g_object_get_data(G_OBJECT(dialog), name));
    }
    
    const char *pid_text = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(pid_combo));
    if (pid_text == NULL) {
        show_error_dialog("Please select a process");
        return;
    }
    
    int pid;
    sscanf(pid_text, "%d", &pid);
    int process_idx = get_process_index(pid);
    
    if (process_idx == -1) {
        show_error_dialog("Process not found");
        gtk_widget_destroy(dialog);
        return;
    }
    
    char process_name[30];
    get_process_name(pid, process_name, sizeof(process_name));
    int task_type = get_task_type(process_name);
    
    int relevant[NUM_RESOURCES] = {0};
    if (task_type == 0) {
        relevant[0] = 1; relevant[1] = 1;
    } else if (task_type == 1) {
        relevant[2] = 1; relevant[3] = 1;
    } else if (task_type == 2) {
        relevant[4] = 1;
    }
    
    int max_demand[NUM_RESOURCES] = {0};
    for (int i = 0; i < NUM_RESOURCES; i++) {
        if (relevant[i]) {
            const char *text = gtk_entry_get_text(GTK_ENTRY(max_entries[i]));
            
            if (text == NULL || strlen(text) == 0) {
                show_error_dialog("Maximum demand for %s cannot be empty.\nPlease enter a valid number (0-%d).", 
                                resource_names[i], total_resources[i]);
                return;
            }
            
            if (!is_valid_integer(text)) {
                show_error_dialog("Invalid input for %s maximum demand.\nPlease enter a valid positive integer (0-%d).", 
                                resource_names[i], total_resources[i]);
                return;
            }
            
            max_demand[i] = atoi(text);
            
            if (max_demand[i] < 0 || max_demand[i] > total_resources[i]) {
                show_error_dialog("Maximum demand for %s must be between 0 and %d.\nYou entered: %d", 
                                resource_names[i], total_resources[i], max_demand[i]);
                return;
            }
            
            maximum_resources[process_idx][i] = max_demand[i];
        }
    }
    
    int request[NUM_RESOURCES] = {0};
    for (int i = 0; i < NUM_RESOURCES; i++) {
        if (relevant[i]) {
            const char *text = gtk_entry_get_text(GTK_ENTRY(req_entries[i]));
            
            if (text == NULL || strlen(text) == 0) {
                show_error_dialog("Request for %s cannot be empty.\nPlease enter a valid number (0-%d).", 
                                resource_names[i], max_demand[i]);
                return;
            }
            
            if (!is_valid_integer(text)) {
                show_error_dialog("Invalid input for %s request.\nPlease enter a valid positive integer (0-%d).", 
                                resource_names[i], max_demand[i]);
                return;
            }
            
            request[i] = atoi(text);
            
            if (request[i] < 0 || request[i] > max_demand[i]) {
                show_error_dialog("Request for %s must be between 0 and %d (your maximum demand).\nYou requested: %d", 
                                resource_names[i], max_demand[i], request[i]);
                return;
            }
            
            if (request[i] > available_resources[i]) {
                show_error_dialog("Not enough %s available.\nAvailable: %d, Requested: %d\nCannot allocate more than available.", 
                                resource_names[i], available_resources[i], request[i]);
                return;
            }
        }
    }
    
    // Tentatively allocate
    for (int i = 0; i < NUM_RESOURCES; i++) {
        if (relevant[i]) {
            available_resources[i] -= request[i];
            allocation_resources[process_idx][i] += request[i];
            need_resources[process_idx][i] = maximum_resources[process_idx][i] - allocation_resources[process_idx][i];
        }
    }
    
    if (is_safe_state()) {
        char log_entry[200];
        sprintf(log_entry, "Resources granted to Process %d (%s) - Safe state confirmed", pid, process_name);
        log_event_to_file(log_entry);
        
        refresh_resource_table_display();
        refresh_allocation_table_display();
        check_and_update_process_state(pid);
        
        char dialog_msg[300];
        snprintf(dialog_msg, sizeof(dialog_msg),
                 "Resources granted to Process %d (%s)\nSystem remains in SAFE state.",
                 pid, process_name);
        show_info_dialog(dialog_msg);
        
        gtk_widget_destroy(dialog);
    } else {
        for (int i = 0; i < NUM_RESOURCES; i++) {
            if (relevant[i]) {
                available_resources[i] += request[i];
                allocation_resources[process_idx][i] -= request[i];
                need_resources[process_idx][i] = maximum_resources[process_idx][i] - allocation_resources[process_idx][i];
            }
        }
        show_error_dialog("Request denied!\nThis allocation would put the system in an UNSAFE STATE.\nThe Banker's Algorithm prevents deadlock by denying this request.");
        
        char log_entry[200];
        sprintf(log_entry, "Resource request DENIED for Process %d (%s) - Unsafe state detected", pid, process_name);
        log_event_to_file(log_entry);
    }
}

void do_release_resources(GtkWidget *widget, gpointer data) {
    GtkWidget *dialog = GTK_WIDGET(data);
    GtkWidget *pid_combo = GTK_WIDGET(g_object_get_data(G_OBJECT(dialog), "pid_combo"));
    
    const char *pid_text = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(pid_combo));
    if (pid_text == NULL) {
        show_error_dialog("Please select a process");
        return;
    }
    
    int pid;
    sscanf(pid_text, "%d", &pid);
    int process_idx = get_process_index(pid);
    
    if (process_idx == -1) {
        show_error_dialog("Process not found");
        gtk_widget_destroy(dialog);
        return;
    }
    
    char process_name[30];
    get_process_name(pid, process_name, sizeof(process_name));
    
    for (int i = 0; i < NUM_RESOURCES; i++) {
        if (allocation_resources[process_idx][i] > 0) {
            available_resources[i] += allocation_resources[process_idx][i];
            allocation_resources[process_idx][i] = 0;
            need_resources[process_idx][i] = 0;
            maximum_resources[process_idx][i] = 0;
        }
    }
    
    char log_entry[100];
    sprintf(log_entry, "Resources released by Process %d (%s)", pid, process_name);
    log_event_to_file(log_entry);
    
    refresh_resource_table_display();
    refresh_allocation_table_display();
    show_info_dialog("All resources released for Process %d (%s)", pid, process_name);
    gtk_widget_destroy(dialog);
}

// Show request resources dialog
void show_request_resources_dialog() {
    if (process_list_store == NULL) {
        show_error_dialog("Process table not initialized.\nPlease go to Process Management first.");
        return;
    }
    
    int eligible_count = 0;
    GtkTreeIter iter;
    gboolean valid = gtk_tree_model_get_iter_first(GTK_TREE_MODEL(process_list_store), &iter);
    while (valid) {
        gchar *state = NULL;
        gtk_tree_model_get(GTK_TREE_MODEL(process_list_store), &iter, 2, &state, -1);
        if (state != NULL && strcmp(state, "TERMINATED") != 0 && strcmp(state, "WAITING") != 0) {
            eligible_count++;
        }
        if (state != NULL) g_free(state);
        valid = gtk_tree_model_iter_next(GTK_TREE_MODEL(process_list_store), &iter);
    }
    
    if (eligible_count == 0) {
        show_error_dialog("No eligible processes for resource request.\nProcesses must be in NEW or READY state (not suspended/WAITING).");
        return;
    }
    
    GtkWidget *dialog;
    GtkWidget *content_area_dialog;
    GtkWidget *main_vbox;
    GtkWidget *grid;
    GtkWidget *pid_label;
    GtkWidget *pid_combo;
    GtkWidget *max_label, *req_label;
    GtkWidget *max_entries[NUM_RESOURCES];
    GtkWidget *req_entries[NUM_RESOURCES];
    GtkWidget *button_box;
    GtkWidget *request_button;
    GtkWidget *cancel_button;
    
    dialog = gtk_dialog_new_with_buttons("Request Resources",
                                         GTK_WINDOW(main_window),
                                         GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
                                         NULL, 0, NULL, NULL);
    
    gtk_window_set_default_size(GTK_WINDOW(dialog), 550, 500);
    gtk_window_set_resizable(GTK_WINDOW(dialog), FALSE);
    
    content_area_dialog = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    
    main_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 15);
    gtk_container_set_border_width(GTK_CONTAINER(main_vbox), 15);
    gtk_container_add(GTK_CONTAINER(content_area_dialog), main_vbox);
    
    grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 12);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 15);
    gtk_box_pack_start(GTK_BOX(main_vbox), grid, FALSE, FALSE, 0);
    
    pid_label = gtk_label_new("Select Process PID:");
    gtk_widget_set_halign(pid_label, GTK_ALIGN_START);
    gtk_grid_attach(GTK_GRID(grid), pid_label, 0, 0, 1, 1);
    
    pid_combo = gtk_combo_box_text_new();
    valid = gtk_tree_model_get_iter_first(GTK_TREE_MODEL(process_list_store), &iter);
    
    while (valid) {
        int pid;
        gchar *name = NULL;
        gchar *state = NULL;
        
        gtk_tree_model_get(GTK_TREE_MODEL(process_list_store), &iter,
                           0, &pid,
                           1, &name,
                           2, &state,
                           -1);
        
        if (state != NULL && strcmp(state, "TERMINATED") != 0 && strcmp(state, "WAITING") != 0 && name != NULL) {
            char display[60];
            snprintf(display, sizeof(display), "%d - %s (%s)", pid, name, state);
            gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(pid_combo), display);
        }
        
        if (name != NULL) g_free(name);
        if (state != NULL) g_free(state);
        
        valid = gtk_tree_model_iter_next(GTK_TREE_MODEL(process_list_store), &iter);
    }
    
    gtk_combo_box_set_active(GTK_COMBO_BOX(pid_combo), 0);
    gtk_widget_set_size_request(pid_combo, 250, -1);
    gtk_grid_attach(GTK_GRID(grid), pid_combo, 1, 0, 1, 1);
    
    GtkWidget *separator = gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_box_pack_start(GTK_BOX(main_vbox), separator, FALSE, FALSE, 5);
    
    max_label = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(max_label), "<b>Maximum Demand</b>");
    gtk_label_set_xalign(GTK_LABEL(max_label), 0.0);
    gtk_box_pack_start(GTK_BOX(main_vbox), max_label, FALSE, FALSE, 5);
    
    GtkWidget *max_grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(max_grid), 8);
    gtk_grid_set_column_spacing(GTK_GRID(max_grid), 10);
    gtk_box_pack_start(GTK_BOX(main_vbox), max_grid, FALSE, FALSE, 0);
    
    for (int i = 0; i < NUM_RESOURCES; i++) {
        GtkWidget *label = gtk_label_new(resource_names[i]);
        gtk_widget_set_halign(label, GTK_ALIGN_START);
        gtk_grid_attach(GTK_GRID(max_grid), label, 0, i, 1, 1);
        
        max_entries[i] = gtk_entry_new();
        gtk_entry_set_placeholder_text(GTK_ENTRY(max_entries[i]), "0");
        gtk_widget_set_size_request(max_entries[i], 100, -1);
        gtk_grid_attach(GTK_GRID(max_grid), max_entries[i], 1, i, 1, 1);
    }
    
    req_label = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(req_label), "<b>Actual Request</b>");
    gtk_label_set_xalign(GTK_LABEL(req_label), 0.0);
    gtk_box_pack_start(GTK_BOX(main_vbox), req_label, FALSE, FALSE, 5);
    
    GtkWidget *req_grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(req_grid), 8);
    gtk_grid_set_column_spacing(GTK_GRID(req_grid), 10);
    gtk_box_pack_start(GTK_BOX(main_vbox), req_grid, FALSE, FALSE, 0);
    
    for (int i = 0; i < NUM_RESOURCES; i++) {
        GtkWidget *label = gtk_label_new(resource_names[i]);
        gtk_widget_set_halign(label, GTK_ALIGN_START);
        gtk_grid_attach(GTK_GRID(req_grid), label, 0, i, 1, 1);
        
        req_entries[i] = gtk_entry_new();
        gtk_entry_set_placeholder_text(GTK_ENTRY(req_entries[i]), "0");
        gtk_widget_set_size_request(req_entries[i], 100, -1);
        gtk_grid_attach(GTK_GRID(req_grid), req_entries[i], 1, i, 1, 1);
    }
    
    ResourceEntries *entries = g_new(ResourceEntries, 1);
    for (int i = 0; i < NUM_RESOURCES; i++) {
        entries->max_entries[i] = max_entries[i];
        entries->req_entries[i] = req_entries[i];
    }
    
    g_signal_connect(pid_combo, "changed", G_CALLBACK(on_pid_combo_changed), entries);
    
    GtkWidget *info_label = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(info_label), "<span size='small' foreground='gray'>Enter maximum demand and actual request for resources\nBanker's Algorithm will check for safe state</span>");
    gtk_label_set_xalign(GTK_LABEL(info_label), 0.0);
    gtk_box_pack_start(GTK_BOX(main_vbox), info_label, FALSE, FALSE, 5);
    
    button_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_box_pack_start(GTK_BOX(button_box), gtk_label_new(NULL), TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(main_vbox), button_box, FALSE, FALSE, 10);
    
    request_button = gtk_button_new_with_label("Request");
    cancel_button = gtk_button_new_with_label("Cancel");
    
    gtk_widget_set_size_request(request_button, 80, 35);
    gtk_widget_set_size_request(cancel_button, 80, 35);
    
    g_object_set_data(G_OBJECT(dialog), "pid_combo", pid_combo);
    for (int i = 0; i < NUM_RESOURCES; i++) {
        char name[50];
        sprintf(name, "max_entry_%d", i);
        g_object_set_data(G_OBJECT(dialog), name, max_entries[i]);
        sprintf(name, "req_entry_%d", i);
        g_object_set_data(G_OBJECT(dialog), name, req_entries[i]);
    }
    
    g_signal_connect(request_button, "clicked", G_CALLBACK(do_request_resources), dialog);
    g_signal_connect_swapped(cancel_button, "clicked", G_CALLBACK(gtk_widget_destroy), dialog);
    
    g_signal_connect_swapped(dialog, "destroy", G_CALLBACK(g_free), entries);
    
    gtk_box_pack_start(GTK_BOX(button_box), request_button, FALSE, FALSE, 5);
    gtk_box_pack_start(GTK_BOX(button_box), cancel_button, FALSE, FALSE, 5);
    
    gtk_widget_show_all(dialog);
    
    on_pid_combo_changed(GTK_COMBO_BOX(pid_combo), entries);
}

// Show release resources dialog
void show_release_resources_dialog() {
    int has_allocation = 0;
    for (int i = 0; i < MAX_PROCESSES; i++) {
        for (int j = 0; j < NUM_RESOURCES; j++) {
            if (allocation_resources[i][j] > 0) {
                has_allocation = 1;
                break;
            }
        }
        if (has_allocation) break;
    }
    
    if (!has_allocation) {
        show_error_dialog("No processes have allocated resources.");
        return;
    }
    
    GtkWidget *dialog;
    GtkWidget *content_area_dialog;
    GtkWidget *main_vbox;
    GtkWidget *grid;
    GtkWidget *pid_label;
    GtkWidget *pid_combo;
    GtkWidget *button_box;
    GtkWidget *release_button;
    GtkWidget *cancel_button;
    GtkWidget *info_label;
    
    dialog = gtk_dialog_new_with_buttons("Release Resources",
                                         GTK_WINDOW(main_window),
                                         GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
                                         NULL, 0, NULL, NULL);
    
    gtk_window_set_default_size(GTK_WINDOW(dialog), 400, 180);
    gtk_window_set_resizable(GTK_WINDOW(dialog), FALSE);
    
    content_area_dialog = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    
    main_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 15);
    gtk_container_set_border_width(GTK_CONTAINER(main_vbox), 15);
    gtk_container_add(GTK_CONTAINER(content_area_dialog), main_vbox);
    
    grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 12);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 15);
    gtk_box_pack_start(GTK_BOX(main_vbox), grid, FALSE, FALSE, 0);
    
    pid_label = gtk_label_new("Process PID (with allocated resources):");
    gtk_widget_set_halign(pid_label, GTK_ALIGN_START);
    gtk_grid_attach(GTK_GRID(grid), pid_label, 0, 0, 1, 1);
    
    pid_combo = gtk_combo_box_text_new();
    
    for (int i = 0; i < MAX_PROCESSES; i++) {
        int has_resources = 0;
        for (int j = 0; j < NUM_RESOURCES; j++) {
            if (allocation_resources[i][j] > 0) {
                has_resources = 1;
                break;
            }
        }
        if (has_resources) {
            GtkTreeIter iter;
            gboolean valid = gtk_tree_model_get_iter_first(GTK_TREE_MODEL(process_list_store), &iter);
            int idx = 0;
            while (valid) {
                if (idx == i) {
                    int pid;
                    gchar *name = NULL;
                    gtk_tree_model_get(GTK_TREE_MODEL(process_list_store), &iter, 0, &pid, 1, &name, -1);
                    if (name != NULL) {
                        char display[50];
                        snprintf(display, sizeof(display), "%d - %s", pid, name);
                        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(pid_combo), display);
                        g_free(name);
                    }
                    break;
                }
                idx++;
                valid = gtk_tree_model_iter_next(GTK_TREE_MODEL(process_list_store), &iter);
            }
        }
    }
    
    gtk_combo_box_set_active(GTK_COMBO_BOX(pid_combo), 0);
    gtk_widget_set_size_request(pid_combo, 200, -1);
    gtk_grid_attach(GTK_GRID(grid), pid_combo, 1, 0, 1, 1);
    
    GtkWidget *separator = gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_box_pack_start(GTK_BOX(main_vbox), separator, FALSE, FALSE, 5);
    
    info_label = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(info_label), "<span size='small' foreground='gray'>Select a process to release all its resources</span>");
    gtk_label_set_xalign(GTK_LABEL(info_label), 0.0);
    gtk_box_pack_start(GTK_BOX(main_vbox), info_label, FALSE, FALSE, 0);
    
    button_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_box_pack_start(GTK_BOX(button_box), gtk_label_new(NULL), TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(main_vbox), button_box, FALSE, FALSE, 10);
    
    release_button = gtk_button_new_with_label("Release All");
    cancel_button = gtk_button_new_with_label("Cancel");
    
    gtk_widget_set_size_request(release_button, 80, 35);
    gtk_widget_set_size_request(cancel_button, 80, 35);
    
    g_object_set_data(G_OBJECT(dialog), "pid_combo", pid_combo);
    
    g_signal_connect(release_button, "clicked", G_CALLBACK(do_release_resources), dialog);
    g_signal_connect_swapped(cancel_button, "clicked", G_CALLBACK(gtk_widget_destroy), dialog);
    
    gtk_box_pack_start(GTK_BOX(button_box), release_button, FALSE, FALSE, 5);
    gtk_box_pack_start(GTK_BOX(button_box), cancel_button, FALSE, FALSE, 5);
    
    gtk_widget_show_all(dialog);
}

// Show deadlock management screen
void show_deadlock_management_screen() {
    if (current_screen != NULL) {
        gtk_widget_destroy(current_screen);
    }
    
    current_screen = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_widget_set_hexpand(current_screen, TRUE);
    gtk_widget_set_vexpand(current_screen, TRUE);
    
    GtkWidget *button_bar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_box_pack_start(GTK_BOX(current_screen), button_bar, FALSE, FALSE, 2);
    
    GtkWidget *btn_request = gtk_button_new_with_label("Request Resources");
    GtkWidget *btn_release = gtk_button_new_with_label("Release Resources");
    GtkWidget *btn_check = gtk_button_new_with_label("Check Safety State");
    
    gtk_widget_set_size_request(btn_request, 150, 40);
    gtk_widget_set_size_request(btn_release, 150, 40);
    gtk_widget_set_size_request(btn_check, 150, 40);
    
    g_signal_connect(btn_request, "clicked", G_CALLBACK(show_request_resources_dialog), NULL);
    g_signal_connect(btn_release, "clicked", G_CALLBACK(show_release_resources_dialog), NULL);
    g_signal_connect(btn_check, "clicked", G_CALLBACK(check_safety_state), NULL);
    
    gtk_box_pack_start(GTK_BOX(button_bar), btn_request, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(button_bar), btn_release, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(button_bar), btn_check, FALSE, FALSE, 0);
    
    GtkWidget *resource_table_label = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(resource_table_label), "<b>Resource Table</b>");
    gtk_label_set_xalign(GTK_LABEL(resource_table_label), 0.0);
    gtk_box_pack_start(GTK_BOX(current_screen), resource_table_label, FALSE, FALSE, 10);
    
    GtkWidget *resource_scrolled = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(resource_scrolled), 
                                   GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_size_request(resource_scrolled, -1, 180);
    gtk_box_pack_start(GTK_BOX(current_screen), resource_scrolled, FALSE, FALSE, 0);
    
    resource_table_view = gtk_tree_view_new();
    resource_list_store = gtk_list_store_new(4, G_TYPE_STRING, G_TYPE_INT, G_TYPE_INT, G_TYPE_INT);
    gtk_tree_view_set_model(GTK_TREE_VIEW(resource_table_view), GTK_TREE_MODEL(resource_list_store));
    
    GtkCellRenderer *renderer;
    GtkTreeViewColumn *column;
    
    renderer = gtk_cell_renderer_text_new();
    column = gtk_tree_view_column_new_with_attributes("Resource", renderer, "text", 0, NULL);
    gtk_tree_view_column_set_min_width(column, 120);
    gtk_tree_view_append_column(GTK_TREE_VIEW(resource_table_view), column);
    
    renderer = gtk_cell_renderer_text_new();
    column = gtk_tree_view_column_new_with_attributes("Available", renderer, "text", 1, NULL);
    gtk_tree_view_column_set_min_width(column, 80);
    gtk_tree_view_append_column(GTK_TREE_VIEW(resource_table_view), column);
    
    renderer = gtk_cell_renderer_text_new();
    column = gtk_tree_view_column_new_with_attributes("Total", renderer, "text", 2, NULL);
    gtk_tree_view_column_set_min_width(column, 80);
    gtk_tree_view_append_column(GTK_TREE_VIEW(resource_table_view), column);
    
    renderer = gtk_cell_renderer_text_new();
    column = gtk_tree_view_column_new_with_attributes("Used", renderer, "text", 3, NULL);
    gtk_tree_view_column_set_min_width(column, 80);
    gtk_tree_view_append_column(GTK_TREE_VIEW(resource_table_view), column);
    
    gtk_container_add(GTK_CONTAINER(resource_scrolled), resource_table_view);
    
    refresh_resource_table_display();
    
    GtkWidget *alloc_table_label = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(alloc_table_label), "<b>Allocation Table</b>");
    gtk_label_set_xalign(GTK_LABEL(alloc_table_label), 0.0);
    gtk_box_pack_start(GTK_BOX(current_screen), alloc_table_label, FALSE, FALSE, 10);
    
    GtkWidget *alloc_scrolled = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(alloc_scrolled), 
                                   GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_vexpand(alloc_scrolled, TRUE);
    gtk_box_pack_start(GTK_BOX(current_screen), alloc_scrolled, TRUE, TRUE, 0);
    
    allocation_table_view = gtk_tree_view_new();
    allocation_list_store = gtk_list_store_new(7, G_TYPE_INT, G_TYPE_STRING, 
                                                G_TYPE_INT, G_TYPE_INT, G_TYPE_INT, G_TYPE_INT, G_TYPE_INT);
    gtk_tree_view_set_model(GTK_TREE_VIEW(allocation_table_view), GTK_TREE_MODEL(allocation_list_store));
    
    renderer = gtk_cell_renderer_text_new();
    column = gtk_tree_view_column_new_with_attributes("PID", renderer, "text", 0, NULL);
    gtk_tree_view_column_set_min_width(column, 60);
    gtk_tree_view_append_column(GTK_TREE_VIEW(allocation_table_view), column);
    
    renderer = gtk_cell_renderer_text_new();
    column = gtk_tree_view_column_new_with_attributes("Name", renderer, "text", 1, NULL);
    gtk_tree_view_column_set_min_width(column, 150);
    gtk_tree_view_append_column(GTK_TREE_VIEW(allocation_table_view), column);
    
    renderer = gtk_cell_renderer_text_new();
    column = gtk_tree_view_column_new_with_attributes("Ambulances", renderer, "text", 2, NULL);
    gtk_tree_view_column_set_min_width(column, 90);
    gtk_tree_view_append_column(GTK_TREE_VIEW(allocation_table_view), column);
    
    renderer = gtk_cell_renderer_text_new();
    column = gtk_tree_view_column_new_with_attributes("Med Kits", renderer, "text", 3, NULL);
    gtk_tree_view_column_set_min_width(column, 80);
    gtk_tree_view_append_column(GTK_TREE_VIEW(allocation_table_view), column);
    
    renderer = gtk_cell_renderer_text_new();
    column = gtk_tree_view_column_new_with_attributes("Police Cars", renderer, "text", 4, NULL);
    gtk_tree_view_column_set_min_width(column, 90);
    gtk_tree_view_append_column(GTK_TREE_VIEW(allocation_table_view), column);
    
    renderer = gtk_cell_renderer_text_new();
    column = gtk_tree_view_column_new_with_attributes("Radio Ch.", renderer, "text", 5, NULL);
    gtk_tree_view_column_set_min_width(column, 80);
    gtk_tree_view_append_column(GTK_TREE_VIEW(allocation_table_view), column);
    
    renderer = gtk_cell_renderer_text_new();
    column = gtk_tree_view_column_new_with_attributes("Fire Trucks", renderer, "text", 6, NULL);
    gtk_tree_view_column_set_min_width(column, 90);
    gtk_tree_view_append_column(GTK_TREE_VIEW(allocation_table_view), column);
    
    gtk_container_add(GTK_CONTAINER(alloc_scrolled), allocation_table_view);
    
    refresh_allocation_table_display();
    
    gtk_container_add(GTK_CONTAINER(content_area), current_screen);
    gtk_widget_show_all(content_area);
}

// ============ END DEADLOCK MANAGEMENT FUNCTIONS ============

// Helper: Check if process already has memory allocated
int is_process_allocated(int pid) {
    for (int i = 0; i < memory_block_count; i++) {
        if (memory_blocks[i].occupied_by_pid == pid) {
            return 1;
        }
    }
    return 0;
}

// Helper: Get process index by PID
int get_process_index(int pid) {
    if (process_list_store == NULL) return -1;
    
    GtkTreeIter iter;
    gboolean valid = gtk_tree_model_get_iter_first(GTK_TREE_MODEL(process_list_store), &iter);
    int index = 0;
    
    while (valid) {
        int current_pid;
        gtk_tree_model_get(GTK_TREE_MODEL(process_list_store), &iter, 0, &current_pid, -1);
        if (current_pid == pid) {
            return index;
        }
        index++;
        valid = gtk_tree_model_iter_next(GTK_TREE_MODEL(process_list_store), &iter);
    }
    return -1;
}

// Helper: Get task type from process name
int get_task_type(const char *name) {
    char lower[30];
    strncpy(lower, name, 29);
    lower[29] = '\0';
    for (int i = 0; lower[i]; i++) {
        lower[i] = tolower(lower[i]);
    }
    if (strstr(lower, "ambulance") != NULL) return 0;
    if (strstr(lower, "police") != NULL) return 1;
    if (strstr(lower, "fire") != NULL) return 2;
    return -1;
}

// Find process by PID and get its state
int find_process_state(int pid, char *state, int state_size) {
    if (process_list_store == NULL) return 0;
    
    GtkTreeIter iter;
    gboolean valid = gtk_tree_model_get_iter_first(GTK_TREE_MODEL(process_list_store), &iter);
    
    while (valid) {
        int current_pid;
        gchar *current_state = NULL;
        gtk_tree_model_get(GTK_TREE_MODEL(process_list_store), &iter,
                           0, &current_pid,
                           2, &current_state,
                           -1);
        
        if (current_pid == pid && current_state != NULL) {
            strncpy(state, current_state, state_size - 1);
            state[state_size - 1] = '\0';
            g_free(current_state);
            return 1;
        }
        if (current_state != NULL) g_free(current_state);
        valid = gtk_tree_model_iter_next(GTK_TREE_MODEL(process_list_store), &iter);
    }
    return 0;
}

// Helper: Check if process has memory allocated AND resources allocated
int has_all_resources_allocated(int pid) {
    int process_idx = get_process_index(pid);
    if (process_idx == -1) return 0;
    
    int has_memory = is_process_allocated(pid);
    
    int has_resources = 0;
    for (int i = 0; i < NUM_RESOURCES; i++) {
        if (allocation_resources[process_idx][i] > 0) {
            has_resources = 1;
            break;
        }
    }
    
    return (has_memory && has_resources);
}

// Helper: Check and update process state based on allocations
void check_and_update_process_state(int pid) {
    char current_state[20];
    if (!find_process_state(pid, current_state, sizeof(current_state))) {
        return;
    }
    
    if (strcmp(current_state, "NEW") == 0) {
        if (has_all_resources_allocated(pid)) {
            update_process_state_in_table(pid, "READY");
            char log_entry[100];
            sprintf(log_entry, "Process %d changed state from NEW to READY", pid);
            log_event_to_file(log_entry);
            
            if (ready_processes_treeview != NULL && gtk_widget_get_visible(ready_processes_treeview)) {
                refresh_ready_processes_display(ready_processes_treeview);
            }
        }
    }
}

// ============ SYSTEM LOGS FUNCTIONS ============

// Read and display log file contents
void refresh_log_display(GtkWidget *widget, gpointer data) {
    GtkTextView *textview = GTK_TEXT_VIEW(data);
    if (textview == NULL || !GTK_IS_TEXT_VIEW(textview)) {
        if (log_textview != NULL && GTK_IS_TEXT_VIEW(log_textview)) {
            textview = GTK_TEXT_VIEW(log_textview);
        } else {
            return;
        }
    }
    
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(textview);
    if (buffer == NULL) return;
    
    gtk_text_buffer_set_text(buffer, "", -1);
    
    FILE *log_file = fopen(LOG_FILE, "r");
    if (log_file == NULL) {
        GtkTextIter iter;
        gtk_text_buffer_get_end_iter(buffer, &iter);
        gtk_text_buffer_insert(buffer, &iter, 
            "====================================================================================================\n"
            "                                                      NO LOG FILE FOUND\n"
            "====================================================================================================\n"
            "The log file (serc_log.txt) does not exist yet.\n"
            "Logs will appear here once you perform actions.\n"
            "====================================================================================================\n", -1);
        return;
    }
    
    char line[1024];
    int line_count = 0;
    GtkTextIter iter;
    gtk_text_buffer_get_end_iter(buffer, &iter);
    
    gtk_text_buffer_insert(buffer, &iter, 
        "===================================================================================================================\n"
        "                                                   SERC MINI-OS SYSTEM LOGS\n"
        "===================================================================================================================\n\n", -1);
    
    while (fgets(line, sizeof(line), log_file) != NULL) {
        line[strcspn(line, "\n")] = 0;
        if (strlen(line) > 0) {
            char formatted_line[1024];
            snprintf(formatted_line, sizeof(formatted_line), "%s\n", line);
            gtk_text_buffer_get_end_iter(buffer, &iter);
            gtk_text_buffer_insert(buffer, &iter, formatted_line, -1);
            line_count++;
        }
    }
    
    fclose(log_file);
    
    char footer[256];
    snprintf(footer, sizeof(footer),
        "\n===================================================================================================================\n"
        "Total Entries: %d\n"
        "===================================================================================================================\n",
        line_count);
    
    gtk_text_buffer_get_end_iter(buffer, &iter);
    gtk_text_buffer_insert(buffer, &iter, footer, -1);
    gtk_text_view_scroll_to_iter(textview, &iter, 0.0, FALSE, 0, 0);
}

void clear_log_file() {
    GtkWidget *dialog = gtk_message_dialog_new(GTK_WINDOW(main_window),
                                    GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
                                    GTK_MESSAGE_QUESTION,
                                    GTK_BUTTONS_YES_NO,
                                    "Are you sure you want to clear all system logs?\n\nThis action cannot be undone.");
    
    gtk_window_set_title(GTK_WINDOW(dialog), "Confirm Clear Logs");
    int result = gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
    
    if (result == GTK_RESPONSE_YES) {
        FILE *log_file = fopen(LOG_FILE, "w");
        if (log_file != NULL) {
            time_t now = time(NULL);
            struct tm *t = localtime(&now);
            char timestamp[30];
            strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", t);
            
            fprintf(log_file, "[%s] System logs cleared by user\n", timestamp);
            fclose(log_file);
            
            show_info_dialog("System logs cleared successfully!");
            
            if (log_textview != NULL && GTK_IS_TEXT_VIEW(log_textview)) {
                refresh_log_display(NULL, log_textview);
            }
        } else {
            show_error_dialog("Could not open log file for clearing.");
        }
    }
}

void on_export_confirm(GtkWidget *button, gpointer data) {
    ExportDialogData *export_data = (ExportDialogData *)data;
    const char *filename = gtk_entry_get_text(GTK_ENTRY(export_data->entry));
    
    if (filename == NULL || strlen(filename) == 0) {
        show_error_dialog("Please enter a valid filename.");
        return;
    }
    
    FILE *src = fopen(LOG_FILE, "r");
    if (src == NULL) {
        show_error_dialog("Could not open source log file.");
        return;
    }
    
    FILE *dst = fopen(filename, "w");
    if (dst == NULL) {
        show_error_dialog("Could not create export file.");
        fclose(src);
        return;
    }
    
    char ch;
    while ((ch = fgetc(src)) != EOF) {
        fputc(ch, dst);
    }
    
    fclose(src);
    fclose(dst);
    
    char message[256];
    snprintf(message, sizeof(message), "Logs exported successfully to:\n%s", filename);
    show_info_dialog(message);
    
    gtk_widget_destroy(export_data->dialog);
    g_free(export_data);
}

void export_log_file() {
    GtkWidget *dialog;
    GtkWidget *content_area_dialog;
    GtkWidget *vbox;
    GtkWidget *label;
    GtkWidget *entry;
    GtkWidget *button_box;
    GtkWidget *export_button;
    GtkWidget *cancel_button;
    ExportDialogData *export_data;
    
    dialog = gtk_dialog_new_with_buttons("Export Logs",
                                         GTK_WINDOW(main_window),
                                         GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
                                         NULL, 0, NULL, NULL);
    
    gtk_window_set_default_size(GTK_WINDOW(dialog), 400, 150);
    gtk_window_set_resizable(GTK_WINDOW(dialog), FALSE);
    
    content_area_dialog = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    
    vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(vbox), 15);
    gtk_container_add(GTK_CONTAINER(content_area_dialog), vbox);
    
    label = gtk_label_new("Enter filename to export logs:");
    gtk_widget_set_halign(label, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(vbox), label, FALSE, FALSE, 0);
    
    entry = gtk_entry_new();
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    char default_name[100];
    strftime(default_name, sizeof(default_name), "serc_log_export_%Y%m%d_%H%M%S.txt", t);
    gtk_entry_set_text(GTK_ENTRY(entry), default_name);
    gtk_box_pack_start(GTK_BOX(vbox), entry, FALSE, FALSE, 0);
    
    button_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_box_pack_start(GTK_BOX(button_box), gtk_label_new(NULL), TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(vbox), button_box, FALSE, FALSE, 10);
    
    export_button = gtk_button_new_with_label("Export");
    cancel_button = gtk_button_new_with_label("Cancel");
    
    export_data = g_new(ExportDialogData, 1);
    export_data->entry = entry;
    export_data->dialog = dialog;
    
    g_signal_connect(export_button, "clicked", G_CALLBACK(on_export_confirm), export_data);
    g_signal_connect_swapped(cancel_button, "clicked", G_CALLBACK(gtk_widget_destroy), dialog);
    
    gtk_box_pack_start(GTK_BOX(button_box), export_button, FALSE, FALSE, 5);
    gtk_box_pack_start(GTK_BOX(button_box), cancel_button, FALSE, FALSE, 5);
    
    gtk_widget_show_all(dialog);
}

void search_logs(GtkWidget *widget, gpointer data) {
    GtkTextView *textview = GTK_TEXT_VIEW(data);
    if (textview == NULL || !GTK_IS_TEXT_VIEW(textview)) {
        if (log_textview != NULL && GTK_IS_TEXT_VIEW(log_textview)) {
            textview = GTK_TEXT_VIEW(log_textview);
        } else {
            return;
        }
    }
    
    const char *search_text = gtk_entry_get_text(GTK_ENTRY(search_entry));
    if (search_text == NULL || strlen(search_text) == 0) {
        refresh_log_display(NULL, textview);
        return;
    }
    
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(textview);
    if (buffer == NULL) return;
    
    gtk_text_buffer_set_text(buffer, "", -1);
    
    FILE *log_file = fopen(LOG_FILE, "r");
    if (log_file == NULL) return;
    
    char line[1024];
    int match_count = 0;
    GtkTextIter iter;
    gtk_text_buffer_get_end_iter(buffer, &iter);
    
    char header[256];
    snprintf(header, sizeof(header),
        "===================================================================================================================\n"
        "                                              SEARCH RESULTS - \"%s\"\n"
        "===================================================================================================================\n\n",
        search_text);
    gtk_text_buffer_insert(buffer, &iter, header, -1);
    
    while (fgets(line, sizeof(line), log_file) != NULL) {
        line[strcspn(line, "\n")] = 0;
        if (strlen(line) > 0 && strstr(line, search_text) != NULL) {
            char formatted_line[1024];
            snprintf(formatted_line, sizeof(formatted_line), "%s\n", line);
            gtk_text_buffer_get_end_iter(buffer, &iter);
            gtk_text_buffer_insert(buffer, &iter, formatted_line, -1);
            match_count++;
        }
    }
    
    fclose(log_file);
    
    char footer[256];
    snprintf(footer, sizeof(footer),
        "\n===================================================================================================================\n"
        "Found %d matching entries\n"
        "===================================================================================================================\n",
        match_count);
    
    gtk_text_buffer_get_end_iter(buffer, &iter);
    gtk_text_buffer_insert(buffer, &iter, footer, -1);
}

void show_system_logs_screen() {
    if (current_screen != NULL) {
        gtk_widget_destroy(current_screen);
    }
    
    current_screen = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_widget_set_hexpand(current_screen, TRUE);
    gtk_widget_set_vexpand(current_screen, TRUE);
    gtk_container_set_border_width(GTK_CONTAINER(current_screen), 10);
    
    GtkWidget *title_label = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(title_label), "<span size='x-large' weight='bold'>System Logs</span>");
    gtk_label_set_xalign(GTK_LABEL(title_label), 0.0);
    gtk_box_pack_start(GTK_BOX(current_screen), title_label, FALSE, FALSE, 10);
    
    GtkWidget *button_bar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_box_pack_start(GTK_BOX(current_screen), button_bar, FALSE, FALSE, 5);
    
    GtkWidget *btn_refresh = gtk_button_new_with_label("Refresh Logs");
    GtkWidget *btn_clear = gtk_button_new_with_label("Clear Logs");
    GtkWidget *btn_export = gtk_button_new_with_label("Export Logs");
    
    gtk_widget_set_size_request(btn_refresh, 120, 35);
    gtk_widget_set_size_request(btn_clear, 120, 35);
    gtk_widget_set_size_request(btn_export, 120, 35);
    
    gtk_box_pack_start(GTK_BOX(button_bar), btn_refresh, FALSE, FALSE, 5);
    gtk_box_pack_start(GTK_BOX(button_bar), btn_clear, FALSE, FALSE, 5);
    gtk_box_pack_start(GTK_BOX(button_bar), btn_export, FALSE, FALSE, 5);
    
    GtkWidget *search_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_box_pack_start(GTK_BOX(current_screen), search_box, FALSE, FALSE, 10);
    
    GtkWidget *search_label = gtk_label_new("Search:");
    gtk_box_pack_start(GTK_BOX(search_box), search_label, FALSE, FALSE, 5);
    
    search_entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(search_entry), "Enter text to search in logs...");
    gtk_widget_set_size_request(search_entry, 300, -1);
    gtk_box_pack_start(GTK_BOX(search_box), search_entry, FALSE, FALSE, 5);
    
    GtkWidget *btn_search = gtk_button_new_with_label("Search");
    gtk_widget_set_size_request(btn_search, 80, 30);
    gtk_box_pack_start(GTK_BOX(search_box), btn_search, FALSE, FALSE, 5);
    
    GtkWidget *btn_reset = gtk_button_new_with_label("Reset");
    gtk_widget_set_size_request(btn_reset, 80, 30);
    gtk_box_pack_start(GTK_BOX(search_box), btn_reset, FALSE, FALSE, 5);
    
    GtkWidget *spacer = gtk_label_new(" ");
    gtk_box_pack_start(GTK_BOX(search_box), spacer, TRUE, TRUE, 0);
    
    GtkWidget *status_label = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(status_label), "<span size='small' foreground='gray'>Logs are stored in: serc_log.txt</span>");
    gtk_label_set_xalign(GTK_LABEL(status_label), 0.0);
    gtk_box_pack_start(GTK_BOX(current_screen), status_label, FALSE, FALSE, 5);
    
    GtkWidget *scrolled_window = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scrolled_window), 
                                   GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_vexpand(scrolled_window, TRUE);
    gtk_box_pack_start(GTK_BOX(current_screen), scrolled_window, TRUE, TRUE, 5);
    
    log_textview = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(log_textview), FALSE);
    gtk_text_view_set_cursor_visible(GTK_TEXT_VIEW(log_textview), FALSE);
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(log_textview), GTK_WRAP_WORD);
    
    GtkCssProvider *css_provider_font = gtk_css_provider_new();
    gtk_css_provider_load_from_data(css_provider_font, 
        "textview { font-family: 'Courier New', monospace; font-size: 10pt; background-color: white; color: black; }", -1, NULL);
    GtkStyleContext *style_context = gtk_widget_get_style_context(log_textview);
    gtk_style_context_add_provider(style_context, GTK_STYLE_PROVIDER(css_provider_font), 
                                   GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    g_object_unref(css_provider_font);
    
    gtk_container_add(GTK_CONTAINER(scrolled_window), log_textview);
    
    g_signal_connect(btn_refresh, "clicked", G_CALLBACK(refresh_log_display), log_textview);
    g_signal_connect(btn_clear, "clicked", G_CALLBACK(clear_log_file), NULL);
    g_signal_connect(btn_export, "clicked", G_CALLBACK(export_log_file), NULL);
    g_signal_connect(btn_search, "clicked", G_CALLBACK(search_logs), log_textview);
    g_signal_connect(btn_reset, "clicked", G_CALLBACK(refresh_log_display), log_textview);
    g_signal_connect(search_entry, "activate", G_CALLBACK(search_logs), log_textview);
    
    refresh_log_display(NULL, log_textview);
    
    gtk_container_add(GTK_CONTAINER(content_area), current_screen);
    gtk_widget_show_all(content_area);
}

// ============ END SYSTEM LOGS FUNCTIONS ============

// ============ MEMORY MANAGEMENT FUNCTIONS ============

void refresh_memory_table_display() {
    if (memory_list_store == NULL) return;
    gtk_list_store_clear(memory_list_store);
    for (int i = 0; i < memory_block_count; i++) {
        GtkTreeIter iter;
        gtk_list_store_append(memory_list_store, &iter);
        gtk_list_store_set(memory_list_store, &iter,
                           0, memory_blocks[i].block_id,
                           1, memory_blocks[i].total_size,
                           2, memory_blocks[i].free_size,
                           3, memory_blocks[i].status,
                           4, memory_blocks[i].occupied_by_pid,
                           -1);
    }
}

int first_fit(int memory_required) {
    for (int i = 0; i < memory_block_count; i++) {
        if (strcmp(memory_blocks[i].status, "FREE") == 0 && memory_blocks[i].free_size >= memory_required) {
            return i;
        }
    }
    return -1;
}

int best_fit(int memory_required) {
    int best_index = -1;
    int best_size = total_memory + 1;
    for (int i = 0; i < memory_block_count; i++) {
        if (strcmp(memory_blocks[i].status, "FREE") == 0 && memory_blocks[i].free_size >= memory_required) {
            if (memory_blocks[i].free_size < best_size) {
                best_size = memory_blocks[i].free_size;
                best_index = i;
            }
        }
    }
    return best_index;
}

void do_allocate_memory(GtkWidget *widget, gpointer data) {
    GtkWidget *dialog = GTK_WIDGET(data);
    GtkWidget *pid_combo = GTK_WIDGET(g_object_get_data(G_OBJECT(dialog), "pid_combo"));
    GtkWidget *strategy_combo = GTK_WIDGET(g_object_get_data(G_OBJECT(dialog), "strategy_combo"));
    
    const char *pid_text = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(pid_combo));
    if (pid_text == NULL) {
        show_error_dialog("Please select a process");
        return;
    }
    
    int pid;
    sscanf(pid_text, "%d", &pid);
    
    char process_name[30];
    if (!get_process_name(pid, process_name, sizeof(process_name))) {
        show_error_dialog("Process with PID %d does not exist", pid);
        gtk_widget_destroy(dialog);
        return;
    }
    
    int memory_required = get_process_memory_requirement(pid);
    if (memory_required <= 0) {
        show_error_dialog("Process has no memory requirement specified", pid);
        gtk_widget_destroy(dialog);
        return;
    }
    
    const char *strategy_text = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(strategy_combo));
    int block_index = -1;
    
    if (strcmp(strategy_text, "First-Fit") == 0) {
        block_index = first_fit(memory_required);
    } else {
        block_index = best_fit(memory_required);
    }
    
    if (block_index == -1) {
        show_error_dialog("No suitable memory block found for %d KB", memory_required);
        gtk_widget_destroy(dialog);
        return;
    }
    
    memory_blocks[block_index].free_size = memory_blocks[block_index].total_size - memory_required;
    strcpy(memory_blocks[block_index].status, "OCCUPIED");
    memory_blocks[block_index].occupied_by_pid = pid;
    
    refresh_memory_table_display();
    
    show_info_dialog("Memory allocated successfully!\n\nProcess: %d (%s)\nBlock: %d\nSize: %d KB", 
                     pid, process_name, block_index, memory_required);
    
    char log_entry[100];
    sprintf(log_entry, "Process %d (%s) allocated Block %d (%d KB) - Strategy: %s", 
            pid, process_name, block_index, memory_required, strategy_text);
    log_event_to_file(log_entry);
    
    check_and_update_process_state(pid);
    
    gtk_widget_destroy(dialog);
    
    if (ready_processes_treeview != NULL && gtk_widget_get_visible(ready_processes_treeview)) {
        refresh_ready_processes_display(ready_processes_treeview);
    }
}

void do_deallocate_memory(GtkWidget *widget, gpointer data) {
    GtkWidget *dialog = GTK_WIDGET(data);
    GtkWidget *pid_combo = GTK_WIDGET(g_object_get_data(G_OBJECT(dialog), "pid_combo"));
    
    const char *pid_text = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(pid_combo));
    if (pid_text == NULL) {
        show_error_dialog("Please select a process");
        return;
    }
    
    int pid;
    sscanf(pid_text, "%d", &pid);
    
    int block_index = -1;
    for (int i = 0; i < memory_block_count; i++) {
        if (memory_blocks[i].occupied_by_pid == pid) {
            block_index = i;
            break;
        }
    }
    
    if (block_index == -1) {
        show_error_dialog("Process %d has no memory allocated", pid);
        gtk_widget_destroy(dialog);
        return;
    }
    
    memory_blocks[block_index].free_size = memory_blocks[block_index].total_size;
    strcpy(memory_blocks[block_index].status, "FREE");
    memory_blocks[block_index].occupied_by_pid = -1;
    
    refresh_memory_table_display();
    
    show_info_dialog("Memory deallocated successfully for Process %d", pid);
    
    char log_entry[100];
    sprintf(log_entry, "Process %d memory deallocated (Block %d freed)", pid, block_index);
    log_event_to_file(log_entry);
    
    gtk_widget_destroy(dialog);
    
    if (ready_processes_treeview != NULL && gtk_widget_get_visible(ready_processes_treeview)) {
        refresh_ready_processes_display(ready_processes_treeview);
    }
}

void show_fragmentation_report() {
    int total_free = 0;
    int internal_waste = 0;
    int free_block_count = 0;
    int occupied_block_count = 0;
    
    for (int i = 0; i < memory_block_count; i++) {
        int used_size = memory_blocks[i].total_size - memory_blocks[i].free_size;
        int wasted_size = (strcmp(memory_blocks[i].status, "OCCUPIED") == 0) ? memory_blocks[i].free_size : 0;
        
        if (strcmp(memory_blocks[i].status, "OCCUPIED") == 0) {
            occupied_block_count++;
            internal_waste += wasted_size;
        } else {
            free_block_count++;
            total_free += memory_blocks[i].free_size;
        }
    }
    
    char report[512];
    snprintf(report, sizeof(report), "Total Blocks: %d\nOccupied Blocks: %d\nFree Blocks: %d\nTotal Free Memory: %d KB\nInternal Fragmentation: %d KB",
            memory_block_count, occupied_block_count, free_block_count, total_free, internal_waste);
    show_info_dialog(report);
    
    char log_entry[200];
    sprintf(log_entry, "Fragmentation report: %d KB internal waste, %d KB free", internal_waste, total_free);
    log_event_to_file(log_entry);
}

void show_allocate_memory_dialog() {
    if (process_list_store == NULL) {
        show_error_dialog("Process table not initialized.\nPlease go to Process Management first.");
        return;
    }
    
    int eligible_count = 0;
    GtkTreeIter iter;
    gboolean valid = gtk_tree_model_get_iter_first(GTK_TREE_MODEL(process_list_store), &iter);
    
    while (valid) {
        int pid;
        gchar *state = NULL;
        gtk_tree_model_get(GTK_TREE_MODEL(process_list_store), &iter, 
                           0, &pid, 
                           2, &state, 
                           -1);
        
        if (state != NULL && !is_process_allocated(pid) &&
            (strcmp(state, "NEW") == 0 || strcmp(state, "READY") == 0)) {
            eligible_count++;
        }
        if (state != NULL) g_free(state);
        valid = gtk_tree_model_iter_next(GTK_TREE_MODEL(process_list_store), &iter);
    }
    
    if (eligible_count == 0) {
        show_error_dialog("No eligible processes for memory allocation.\n"
                         "Processes must be in NEW or READY state and not already have allocated memory.");
        return;
    }
    
    GtkWidget *dialog;
    GtkWidget *content_area_dialog;
    GtkWidget *main_vbox;
    GtkWidget *grid;
    GtkWidget *pid_label;
    GtkWidget *pid_combo;
    GtkWidget *strategy_label;
    GtkWidget *strategy_combo;
    GtkWidget *button_box;
    GtkWidget *allocate_button;
    GtkWidget *cancel_button;
    GtkWidget *info_label;
    
    dialog = gtk_dialog_new_with_buttons("Allocate Memory",
                                         GTK_WINDOW(main_window),
                                         GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
                                         NULL, 0, NULL, NULL);
    
    gtk_window_set_default_size(GTK_WINDOW(dialog), 400, 220);
    gtk_window_set_resizable(GTK_WINDOW(dialog), FALSE);
    
    content_area_dialog = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    
    main_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 15);
    gtk_container_set_border_width(GTK_CONTAINER(main_vbox), 15);
    gtk_container_add(GTK_CONTAINER(content_area_dialog), main_vbox);
    
    grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 12);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 15);
    gtk_box_pack_start(GTK_BOX(main_vbox), grid, FALSE, FALSE, 0);
    
    pid_label = gtk_label_new("Process PID:");
    gtk_widget_set_halign(pid_label, GTK_ALIGN_START);
    gtk_grid_attach(GTK_GRID(grid), pid_label, 0, 0, 1, 1);
    
    pid_combo = gtk_combo_box_text_new();
    
    valid = gtk_tree_model_get_iter_first(GTK_TREE_MODEL(process_list_store), &iter);
    while (valid) {
        int pid;
        gchar *name = NULL;
        gchar *state = NULL;
        gtk_tree_model_get(GTK_TREE_MODEL(process_list_store), &iter, 
                           0, &pid, 
                           1, &name, 
                           2, &state, 
                           -1);
        
        if (state != NULL && !is_process_allocated(pid) &&
            (strcmp(state, "NEW") == 0 || strcmp(state, "READY") == 0) && name != NULL) {
            char display[50];
            snprintf(display, sizeof(display), "%d - %s", pid, name);
            gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(pid_combo), display);
        }
        if (name != NULL) g_free(name);
        if (state != NULL) g_free(state);
        valid = gtk_tree_model_iter_next(GTK_TREE_MODEL(process_list_store), &iter);
    }
    
    if (gtk_combo_box_get_active(GTK_COMBO_BOX(pid_combo)) < 0) {
        gtk_combo_box_set_active(GTK_COMBO_BOX(pid_combo), 0);
    }
    gtk_widget_set_size_request(pid_combo, 200, -1);
    gtk_grid_attach(GTK_GRID(grid), pid_combo, 1, 0, 1, 1);
    
    strategy_label = gtk_label_new("Allocation Strategy:");
    gtk_widget_set_halign(strategy_label, GTK_ALIGN_START);
    gtk_grid_attach(GTK_GRID(grid), strategy_label, 0, 1, 1, 1);
    
    strategy_combo = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(strategy_combo), "First-Fit");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(strategy_combo), "Best-Fit");
    gtk_combo_box_set_active(GTK_COMBO_BOX(strategy_combo), 0);
    gtk_widget_set_size_request(strategy_combo, 200, -1);
    gtk_grid_attach(GTK_GRID(grid), strategy_combo, 1, 1, 1, 1);
    
    GtkWidget *separator = gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_box_pack_start(GTK_BOX(main_vbox), separator, FALSE, FALSE, 5);
    
    info_label = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(info_label), "<span size='small' foreground='gray'>Select a process and allocation strategy</span>");
    gtk_label_set_xalign(GTK_LABEL(info_label), 0.0);
    gtk_box_pack_start(GTK_BOX(main_vbox), info_label, FALSE, FALSE, 0);
    
    button_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_box_pack_start(GTK_BOX(button_box), gtk_label_new(NULL), TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(main_vbox), button_box, FALSE, FALSE, 10);
    
    allocate_button = gtk_button_new_with_label("Allocate");
    cancel_button = gtk_button_new_with_label("Cancel");
    
    gtk_widget_set_size_request(allocate_button, 80, 35);
    gtk_widget_set_size_request(cancel_button, 80, 35);
    
    g_object_set_data(G_OBJECT(dialog), "pid_combo", pid_combo);
    g_object_set_data(G_OBJECT(dialog), "strategy_combo", strategy_combo);
    
    g_signal_connect(allocate_button, "clicked", G_CALLBACK(do_allocate_memory), dialog);
    g_signal_connect_swapped(cancel_button, "clicked", G_CALLBACK(gtk_widget_destroy), dialog);
    
    gtk_box_pack_start(GTK_BOX(button_box), allocate_button, FALSE, FALSE, 5);
    gtk_box_pack_start(GTK_BOX(button_box), cancel_button, FALSE, FALSE, 5);
    
    gtk_widget_show_all(dialog);
}

void show_deallocate_memory_dialog() {
    GtkWidget *dialog;
    GtkWidget *content_area_dialog;
    GtkWidget *main_vbox;
    GtkWidget *grid;
    GtkWidget *pid_label;
    GtkWidget *pid_combo;
    GtkWidget *button_box;
    GtkWidget *deallocate_button;
    GtkWidget *cancel_button;
    GtkWidget *info_label;
    
    int has_allocated = 0;
    for (int i = 0; i < memory_block_count; i++) {
        if (memory_blocks[i].occupied_by_pid != -1) {
            has_allocated = 1;
            break;
        }
    }
    
    if (!has_allocated) {
        show_error_dialog("No processes have allocated memory.");
        return;
    }
    
    dialog = gtk_dialog_new_with_buttons("Deallocate Memory",
                                         GTK_WINDOW(main_window),
                                         GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
                                         NULL, 0, NULL, NULL);
    
    gtk_window_set_default_size(GTK_WINDOW(dialog), 400, 180);
    gtk_window_set_resizable(GTK_WINDOW(dialog), FALSE);
    
    content_area_dialog = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    
    main_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 15);
    gtk_container_set_border_width(GTK_CONTAINER(main_vbox), 15);
    gtk_container_add(GTK_CONTAINER(content_area_dialog), main_vbox);
    
    grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 12);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 15);
    gtk_box_pack_start(GTK_BOX(main_vbox), grid, FALSE, FALSE, 0);
    
    pid_label = gtk_label_new("Process PID (with allocated memory):");
    gtk_widget_set_halign(pid_label, GTK_ALIGN_START);
    gtk_grid_attach(GTK_GRID(grid), pid_label, 0, 0, 1, 1);
    
    pid_combo = gtk_combo_box_text_new();
    for (int i = 0; i < memory_block_count; i++) {
        if (memory_blocks[i].occupied_by_pid != -1) {
            int pid = memory_blocks[i].occupied_by_pid;
            char name[30];
            if (get_process_name(pid, name, sizeof(name))) {
                char display[50];
                snprintf(display, sizeof(display), "%d - %s", pid, name);
                gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(pid_combo), display);
            }
        }
    }
    gtk_combo_box_set_active(GTK_COMBO_BOX(pid_combo), 0);
    gtk_widget_set_size_request(pid_combo, 200, -1);
    gtk_grid_attach(GTK_GRID(grid), pid_combo, 1, 0, 1, 1);
    
    GtkWidget *separator = gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_box_pack_start(GTK_BOX(main_vbox), separator, FALSE, FALSE, 5);
    
    info_label = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(info_label), "<span size='small' foreground='gray'>Select a process to deallocate its memory</span>");
    gtk_label_set_xalign(GTK_LABEL(info_label), 0.0);
    gtk_box_pack_start(GTK_BOX(main_vbox), info_label, FALSE, FALSE, 0);
    
    button_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_box_pack_start(GTK_BOX(button_box), gtk_label_new(NULL), TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(main_vbox), button_box, FALSE, FALSE, 10);
    
    deallocate_button = gtk_button_new_with_label("Deallocate");
    cancel_button = gtk_button_new_with_label("Cancel");
    
    gtk_widget_set_size_request(deallocate_button, 80, 35);
    gtk_widget_set_size_request(cancel_button, 80, 35);
    
    g_object_set_data(G_OBJECT(dialog), "pid_combo", pid_combo);
    
    g_signal_connect(deallocate_button, "clicked", G_CALLBACK(do_deallocate_memory), dialog);
    g_signal_connect_swapped(cancel_button, "clicked", G_CALLBACK(gtk_widget_destroy), dialog);
    
    gtk_box_pack_start(GTK_BOX(button_box), deallocate_button, FALSE, FALSE, 5);
    gtk_box_pack_start(GTK_BOX(button_box), cancel_button, FALSE, FALSE, 5);
    
    gtk_widget_show_all(dialog);
}

void show_memory_management_screen() {
    if (current_screen != NULL) {
        gtk_widget_destroy(current_screen);
    }
    
    current_screen = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_widget_set_hexpand(current_screen, TRUE);
    gtk_widget_set_vexpand(current_screen, TRUE);
    
    GtkWidget *button_bar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_box_pack_start(GTK_BOX(current_screen), button_bar, FALSE, FALSE, 2);
    
    GtkWidget *btn_allocate = gtk_button_new_with_label("Allocate Memory");
    GtkWidget *btn_deallocate = gtk_button_new_with_label("Deallocate Memory");
    GtkWidget *btn_fragmentation = gtk_button_new_with_label("View Fragmentation");
    
    gtk_widget_set_size_request(btn_allocate, 150, 40);
    gtk_widget_set_size_request(btn_deallocate, 150, 40);
    gtk_widget_set_size_request(btn_fragmentation, 150, 40);
    
    g_signal_connect(btn_allocate, "clicked", G_CALLBACK(show_allocate_memory_dialog), NULL);
    g_signal_connect(btn_deallocate, "clicked", G_CALLBACK(show_deallocate_memory_dialog), NULL);
    g_signal_connect(btn_fragmentation, "clicked", G_CALLBACK(show_fragmentation_report), NULL);
    
    gtk_box_pack_start(GTK_BOX(button_bar), btn_allocate, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(button_bar), btn_deallocate, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(button_bar), btn_fragmentation, FALSE, FALSE, 0);
    
    GtkWidget *table_label = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(table_label), "<b>Memory Table</b>");
    gtk_label_set_xalign(GTK_LABEL(table_label), 0.0);
    gtk_box_pack_start(GTK_BOX(current_screen), table_label, FALSE, FALSE, 10);
    
    GtkWidget *scrolled_window = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scrolled_window), 
                                   GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_vexpand(scrolled_window, TRUE);
    gtk_box_pack_start(GTK_BOX(current_screen), scrolled_window, TRUE, TRUE, 0);
    
    memory_table_view = gtk_tree_view_new();
    memory_list_store = gtk_list_store_new(5, G_TYPE_INT, G_TYPE_INT, G_TYPE_INT, G_TYPE_STRING, G_TYPE_INT);
    gtk_tree_view_set_model(GTK_TREE_VIEW(memory_table_view), GTK_TREE_MODEL(memory_list_store));
    
    GtkCellRenderer *renderer;
    GtkTreeViewColumn *column;
    
    renderer = gtk_cell_renderer_text_new();
    column = gtk_tree_view_column_new_with_attributes("Block", renderer, "text", 0, NULL);
    gtk_tree_view_column_set_min_width(column, 80);
    gtk_tree_view_append_column(GTK_TREE_VIEW(memory_table_view), column);
    
    renderer = gtk_cell_renderer_text_new();
    column = gtk_tree_view_column_new_with_attributes("Total (KB)", renderer, "text", 1, NULL);
    gtk_tree_view_column_set_min_width(column, 100);
    gtk_tree_view_append_column(GTK_TREE_VIEW(memory_table_view), column);
    
    renderer = gtk_cell_renderer_text_new();
    column = gtk_tree_view_column_new_with_attributes("Free (KB)", renderer, "text", 2, NULL);
    gtk_tree_view_column_set_min_width(column, 100);
    gtk_tree_view_append_column(GTK_TREE_VIEW(memory_table_view), column);
    
    renderer = gtk_cell_renderer_text_new();
    column = gtk_tree_view_column_new_with_attributes("Status", renderer, "text", 3, NULL);
    gtk_tree_view_column_set_min_width(column, 120);
    gtk_tree_view_append_column(GTK_TREE_VIEW(memory_table_view), column);
    
    renderer = gtk_cell_renderer_text_new();
    column = gtk_tree_view_column_new_with_attributes("PID", renderer, "text", 4, NULL);
    gtk_tree_view_column_set_min_width(column, 80);
    gtk_tree_view_append_column(GTK_TREE_VIEW(memory_table_view), column);
    
    gtk_container_add(GTK_CONTAINER(scrolled_window), memory_table_view);
    
    int total_used = 0;
    int total_free = 0;
    for (int i = 0; i < memory_block_count; i++) {
        if (strcmp(memory_blocks[i].status, "OCCUPIED") == 0) {
            total_used += memory_blocks[i].total_size - memory_blocks[i].free_size;
        } else {
            total_free += memory_blocks[i].free_size;
        }
    }
    
    GtkWidget *summary_label = gtk_label_new(NULL);
    char summary_text[512];
    snprintf(summary_text, sizeof(summary_text), 
             "<span size='large' weight='bold' foreground='#2c3e50'>Total Memory: %d KB    |    Used: %d KB    |    Free: %d KB</span>", 
             total_memory, total_used, total_free);
    gtk_label_set_markup(GTK_LABEL(summary_label), summary_text);
    gtk_label_set_xalign(GTK_LABEL(summary_label), 0.0);
    gtk_box_pack_start(GTK_BOX(current_screen), summary_label, FALSE, FALSE, 15);
    
    refresh_memory_table_display();
    
    gtk_container_add(GTK_CONTAINER(content_area), current_screen);
    gtk_widget_show_all(content_area);
}

// ============ END MEMORY MANAGEMENT FUNCTIONS ============

// Suspend, Resume, Terminate, Create Process dialogs
void on_suspend_confirm_clicked(GtkWidget *widget, gpointer data) {
    GtkWidget *dialog = GTK_WIDGET(data);
    GtkWidget *pid_combo = GTK_WIDGET(g_object_get_data(G_OBJECT(dialog), "pid_combo"));
    
    const char *pid_text = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(pid_combo));
    if (pid_text == NULL) {
        show_error_dialog("Please select a process");
        return;
    }
    
    int pid;
    sscanf(pid_text, "%d", &pid);
    char current_state[20];
    
    if (!find_process_state(pid, current_state, sizeof(current_state))) {
        show_error_dialog("Process with PID %d does not exist", pid);
        gtk_widget_destroy(dialog);
        return;
    }
    
    if (strcmp(current_state, "TERMINATED") == 0) {
        show_error_dialog("Process %d is already terminated. Cannot suspend a terminated process.", pid);
        gtk_widget_destroy(dialog);
        return;
    }
    
    if (strcmp(current_state, "WAITING") == 0) {
        show_error_dialog("Process %d is already suspended", pid);
        gtk_widget_destroy(dialog);
        return;
    }
    
    update_process_state_in_table(pid, "WAITING");
    show_info_dialog("Process %d has been suspended successfully.", pid);
    
    char log_entry[100];
    sprintf(log_entry, "Process %d suspended (state changed to WAITING)", pid);
    log_event_to_file(log_entry);
    
    gtk_widget_destroy(dialog);
}

void show_suspend_process_dialog() {
    if (process_list_store == NULL) {
        show_error_dialog("Process table not initialized.\nPlease go to Process Management first.");
        return;
    }
    
    int eligible_count = 0;
    GtkTreeIter iter;
    gboolean valid = gtk_tree_model_get_iter_first(GTK_TREE_MODEL(process_list_store), &iter);
    
    while (valid) {
        gchar *state = NULL;
        gtk_tree_model_get(GTK_TREE_MODEL(process_list_store), &iter, 2, &state, -1);
        if (state != NULL && strcmp(state, "TERMINATED") != 0 && strcmp(state, "WAITING") != 0) {
            eligible_count++;
        }
        if (state != NULL) g_free(state);
        valid = gtk_tree_model_iter_next(GTK_TREE_MODEL(process_list_store), &iter);
    }
    
    if (eligible_count == 0) {
        show_error_dialog("No processes available to suspend.\nOnly NEW or READY processes can be suspended.");
        return;
    }
    
    GtkWidget *dialog;
    GtkWidget *content_area_dialog;
    GtkWidget *main_vbox;
    GtkWidget *grid;
    GtkWidget *pid_label;
    GtkWidget *pid_combo;
    GtkWidget *button_box;
    GtkWidget *suspend_button;
    GtkWidget *cancel_button;
    GtkWidget *info_label;
    
    dialog = gtk_dialog_new_with_buttons("Suspend Process",
                                         GTK_WINDOW(main_window),
                                         GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
                                         NULL, 0, NULL, NULL);
    
    gtk_window_set_default_size(GTK_WINDOW(dialog), 400, 200);
    gtk_window_set_resizable(GTK_WINDOW(dialog), FALSE);
    
    content_area_dialog = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    
    main_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 15);
    gtk_container_set_border_width(GTK_CONTAINER(main_vbox), 15);
    gtk_container_add(GTK_CONTAINER(content_area_dialog), main_vbox);
    
    grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 12);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 15);
    gtk_box_pack_start(GTK_BOX(main_vbox), grid, FALSE, FALSE, 0);
    
    pid_label = gtk_label_new("Select Process to Suspend:");
    gtk_widget_set_halign(pid_label, GTK_ALIGN_START);
    gtk_grid_attach(GTK_GRID(grid), pid_label, 0, 0, 1, 1);
    
    pid_combo = gtk_combo_box_text_new();
    
    valid = gtk_tree_model_get_iter_first(GTK_TREE_MODEL(process_list_store), &iter);
    while (valid) {
        int pid;
        gchar *name = NULL;
        gchar *state = NULL;
        gtk_tree_model_get(GTK_TREE_MODEL(process_list_store), &iter,
                           0, &pid,
                           1, &name,
                           2, &state,
                           -1);
        
        if (state != NULL && strcmp(state, "TERMINATED") != 0 && strcmp(state, "WAITING") != 0 && name != NULL) {
            char display[60];
            snprintf(display, sizeof(display), "%d - %s (%s)", pid, name, state);
            gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(pid_combo), display);
        }
        
        if (name != NULL) g_free(name);
        if (state != NULL) g_free(state);
        
        valid = gtk_tree_model_iter_next(GTK_TREE_MODEL(process_list_store), &iter);
    }
    
    gtk_combo_box_set_active(GTK_COMBO_BOX(pid_combo), 0);
    gtk_widget_set_size_request(pid_combo, 250, -1);
    gtk_grid_attach(GTK_GRID(grid), pid_combo, 1, 0, 1, 1);
    
    GtkWidget *separator = gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_box_pack_start(GTK_BOX(main_vbox), separator, FALSE, FALSE, 5);
    
    info_label = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(info_label), "<span size='small' foreground='gray'>Select a process to suspend (NEW or READY processes only)</span>");
    gtk_label_set_xalign(GTK_LABEL(info_label), 0.0);
    gtk_box_pack_start(GTK_BOX(main_vbox), info_label, FALSE, FALSE, 0);
    
    button_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_box_pack_start(GTK_BOX(button_box), gtk_label_new(NULL), TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(main_vbox), button_box, FALSE, FALSE, 10);
    
    suspend_button = gtk_button_new_with_label("Suspend");
    cancel_button = gtk_button_new_with_label("Cancel");
    
    gtk_widget_set_size_request(suspend_button, 80, 35);
    gtk_widget_set_size_request(cancel_button, 80, 35);
    
    g_object_set_data(G_OBJECT(dialog), "pid_combo", pid_combo);
    
    g_signal_connect(suspend_button, "clicked", G_CALLBACK(on_suspend_confirm_clicked), dialog);
    g_signal_connect_swapped(cancel_button, "clicked", G_CALLBACK(gtk_widget_destroy), dialog);
    
    gtk_box_pack_start(GTK_BOX(button_box), suspend_button, FALSE, FALSE, 5);
    gtk_box_pack_start(GTK_BOX(button_box), cancel_button, FALSE, FALSE, 5);
    
    gtk_widget_show_all(dialog);
}

void on_resume_confirm_clicked(GtkWidget *widget, gpointer data) {
    GtkWidget *dialog = GTK_WIDGET(data);
    GtkWidget *pid_combo = GTK_WIDGET(g_object_get_data(G_OBJECT(dialog), "pid_combo"));
    
    const char *pid_text = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(pid_combo));
    if (pid_text == NULL) {
        show_error_dialog("Please select a process");
        return;
    }
    
    int pid;
    sscanf(pid_text, "%d", &pid);
    char current_state[20];
    
    if (!find_process_state(pid, current_state, sizeof(current_state))) {
        show_error_dialog("Process with PID %d does not exist", pid);
        gtk_widget_destroy(dialog);
        return;
    }
    
    if (strcmp(current_state, "TERMINATED") == 0) {
        show_error_dialog("Process %d is terminated. Cannot resume a terminated process.", pid);
        gtk_widget_destroy(dialog);
        return;
    }
    
    if (strcmp(current_state, "READY") == 0) {
        show_error_dialog("Process %d is already in READY state.", pid);
        gtk_widget_destroy(dialog);
        return;
    }
    
    if (strcmp(current_state, "NEW") == 0) {
        show_error_dialog("Process %d is already in NEW state and not suspended.", pid);
        gtk_widget_destroy(dialog);
        return;
    }
    
    if (strcmp(current_state, "WAITING") != 0) {
        show_error_dialog("Process %d is not suspended. Only suspended processes can be resumed.", pid);
        gtk_widget_destroy(dialog);
        return;
    }
    
    if (has_all_resources_allocated(pid)) {
        update_process_state_in_table(pid, "READY");
        show_info_dialog("Process %d has been resumed successfully and is now in READY state.", pid);
        
        char log_entry[100];
        sprintf(log_entry, "Process %d resumed (state changed to READY)", pid);
        log_event_to_file(log_entry);
    } else {
        update_process_state_in_table(pid, "NEW");
        show_info_dialog("Process %d has been resumed successfully and is now in NEW state.\nNote: Process still needs memory and/or resources to become READY.", pid);
        
        char log_entry[100];
        sprintf(log_entry, "Process %d resumed (state changed to NEW - needs memory/resources)", pid);
        log_event_to_file(log_entry);
    }
    
    gtk_widget_destroy(dialog);
}

void show_resume_process_dialog() {
    if (process_list_store == NULL) {
        show_error_dialog("Process table not initialized.\nPlease go to Process Management first.");
        return;
    }
    
    int eligible_count = 0;
    GtkTreeIter iter;
    gboolean valid = gtk_tree_model_get_iter_first(GTK_TREE_MODEL(process_list_store), &iter);
    
    while (valid) {
        gchar *state = NULL;
        gtk_tree_model_get(GTK_TREE_MODEL(process_list_store), &iter, 2, &state, -1);
        if (state != NULL && strcmp(state, "WAITING") == 0) {
            eligible_count++;
        }
        if (state != NULL) g_free(state);
        valid = gtk_tree_model_iter_next(GTK_TREE_MODEL(process_list_store), &iter);
    }
    
    if (eligible_count == 0) {
        show_error_dialog("No suspended processes available to resume.");
        return;
    }
    
    GtkWidget *dialog;
    GtkWidget *content_area_dialog;
    GtkWidget *main_vbox;
    GtkWidget *grid;
    GtkWidget *pid_label;
    GtkWidget *pid_combo;
    GtkWidget *button_box;
    GtkWidget *resume_button;
    GtkWidget *cancel_button;
    GtkWidget *info_label;
    
    dialog = gtk_dialog_new_with_buttons("Resume Process",
                                         GTK_WINDOW(main_window),
                                         GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
                                         NULL, 0, NULL, NULL);
    
    gtk_window_set_default_size(GTK_WINDOW(dialog), 400, 200);
    gtk_window_set_resizable(GTK_WINDOW(dialog), FALSE);
    
    content_area_dialog = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    
    main_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 15);
    gtk_container_set_border_width(GTK_CONTAINER(main_vbox), 15);
    gtk_container_add(GTK_CONTAINER(content_area_dialog), main_vbox);
    
    grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 12);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 15);
    gtk_box_pack_start(GTK_BOX(main_vbox), grid, FALSE, FALSE, 0);
    
    pid_label = gtk_label_new("Select Process to Resume:");
    gtk_widget_set_halign(pid_label, GTK_ALIGN_START);
    gtk_grid_attach(GTK_GRID(grid), pid_label, 0, 0, 1, 1);
    
    pid_combo = gtk_combo_box_text_new();
    
    valid = gtk_tree_model_get_iter_first(GTK_TREE_MODEL(process_list_store), &iter);
    while (valid) {
        int pid;
        gchar *name = NULL;
        gchar *state = NULL;
        gtk_tree_model_get(GTK_TREE_MODEL(process_list_store), &iter,
                           0, &pid,
                           1, &name,
                           2, &state,
                           -1);
        
        if (state != NULL && strcmp(state, "WAITING") == 0 && name != NULL) {
            char display[60];
            snprintf(display, sizeof(display), "%d - %s", pid, name);
            gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(pid_combo), display);
        }
        
        if (name != NULL) g_free(name);
        if (state != NULL) g_free(state);
        
        valid = gtk_tree_model_iter_next(GTK_TREE_MODEL(process_list_store), &iter);
    }
    
    gtk_combo_box_set_active(GTK_COMBO_BOX(pid_combo), 0);
    gtk_widget_set_size_request(pid_combo, 250, -1);
    gtk_grid_attach(GTK_GRID(grid), pid_combo, 1, 0, 1, 1);
    
    GtkWidget *separator = gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_box_pack_start(GTK_BOX(main_vbox), separator, FALSE, FALSE, 5);
    
    info_label = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(info_label), "<span size='small' foreground='gray'>Select a suspended process to resume</span>");
    gtk_label_set_xalign(GTK_LABEL(info_label), 0.0);
    gtk_box_pack_start(GTK_BOX(main_vbox), info_label, FALSE, FALSE, 0);
    
    button_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_box_pack_start(GTK_BOX(button_box), gtk_label_new(NULL), TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(main_vbox), button_box, FALSE, FALSE, 10);
    
    resume_button = gtk_button_new_with_label("Resume");
    cancel_button = gtk_button_new_with_label("Cancel");
    
    gtk_widget_set_size_request(resume_button, 80, 35);
    gtk_widget_set_size_request(cancel_button, 80, 35);
    
    g_object_set_data(G_OBJECT(dialog), "pid_combo", pid_combo);
    
    g_signal_connect(resume_button, "clicked", G_CALLBACK(on_resume_confirm_clicked), dialog);
    g_signal_connect_swapped(cancel_button, "clicked", G_CALLBACK(gtk_widget_destroy), dialog);
    
    gtk_box_pack_start(GTK_BOX(button_box), resume_button, FALSE, FALSE, 5);
    gtk_box_pack_start(GTK_BOX(button_box), cancel_button, FALSE, FALSE, 5);
    
    gtk_widget_show_all(dialog);
}

void on_terminate_confirm_clicked(GtkWidget *widget, gpointer data) {
    GtkWidget *dialog = GTK_WIDGET(data);
    GtkWidget *pid_combo = GTK_WIDGET(g_object_get_data(G_OBJECT(dialog), "pid_combo"));
    
    const char *pid_text = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(pid_combo));
    if (pid_text == NULL) {
        show_error_dialog("Please select a process");
        return;
    }
    
    int pid;
    sscanf(pid_text, "%d", &pid);
    char current_state[20];
    
    if (!find_process_state(pid, current_state, sizeof(current_state))) {
        show_error_dialog("Process with PID %d does not exist", pid);
        gtk_widget_destroy(dialog);
        return;
    }
    
    if (strcmp(current_state, "TERMINATED") == 0) {
        show_error_dialog("Process %d is already terminated.", pid);
        gtk_widget_destroy(dialog);
        return;
    }
    
    // Completely remove the process
    remove_process_completely(pid);
    
    show_info_dialog("Process %d has been terminated and removed from the system.", pid);
    
    char log_entry[100];
    sprintf(log_entry, "Process %d terminated", pid);
    log_event_to_file(log_entry);
    
    gtk_widget_destroy(dialog);
}

void show_terminate_process_dialog() {
    if (process_list_store == NULL) {
        show_error_dialog("Process table not initialized.\nPlease go to Process Management first.");
        return;
    }
    
    int eligible_count = 0;
    GtkTreeIter iter;
    gboolean valid = gtk_tree_model_get_iter_first(GTK_TREE_MODEL(process_list_store), &iter);
    
    while (valid) {
        gchar *state = NULL;
        gtk_tree_model_get(GTK_TREE_MODEL(process_list_store), &iter, 2, &state, -1);
        if (state != NULL && strcmp(state, "TERMINATED") != 0) {
            eligible_count++;
        }
        if (state != NULL) g_free(state);
        valid = gtk_tree_model_iter_next(GTK_TREE_MODEL(process_list_store), &iter);
    }
    
    if (eligible_count == 0) {
        show_error_dialog("No active processes available to terminate.");
        return;
    }
    
    GtkWidget *dialog;
    GtkWidget *content_area_dialog;
    GtkWidget *main_vbox;
    GtkWidget *grid;
    GtkWidget *pid_label;
    GtkWidget *pid_combo;
    GtkWidget *button_box;
    GtkWidget *terminate_button;
    GtkWidget *cancel_button;
    GtkWidget *info_label;
    
    dialog = gtk_dialog_new_with_buttons("Terminate Process",
                                         GTK_WINDOW(main_window),
                                         GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
                                         NULL, 0, NULL, NULL);
    
    gtk_window_set_default_size(GTK_WINDOW(dialog), 400, 200);
    gtk_window_set_resizable(GTK_WINDOW(dialog), FALSE);
    
    content_area_dialog = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    
    main_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 15);
    gtk_container_set_border_width(GTK_CONTAINER(main_vbox), 15);
    gtk_container_add(GTK_CONTAINER(content_area_dialog), main_vbox);
    
    grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 12);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 15);
    gtk_box_pack_start(GTK_BOX(main_vbox), grid, FALSE, FALSE, 0);
    
    pid_label = gtk_label_new("Select Process to Terminate:");
    gtk_widget_set_halign(pid_label, GTK_ALIGN_START);
    gtk_grid_attach(GTK_GRID(grid), pid_label, 0, 0, 1, 1);
    
    pid_combo = gtk_combo_box_text_new();
    
    valid = gtk_tree_model_get_iter_first(GTK_TREE_MODEL(process_list_store), &iter);
    while (valid) {
        int pid;
        gchar *name = NULL;
        gchar *state = NULL;
        gtk_tree_model_get(GTK_TREE_MODEL(process_list_store), &iter,
                           0, &pid,
                           1, &name,
                           2, &state,
                           -1);
        
        if (state != NULL && strcmp(state, "TERMINATED") != 0 && name != NULL) {
            char display[60];
            snprintf(display, sizeof(display), "%d - %s (%s)", pid, name, state);
            gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(pid_combo), display);
        }
        
        if (name != NULL) g_free(name);
        if (state != NULL) g_free(state);
        
        valid = gtk_tree_model_iter_next(GTK_TREE_MODEL(process_list_store), &iter);
    }
    
    gtk_combo_box_set_active(GTK_COMBO_BOX(pid_combo), 0);
    gtk_widget_set_size_request(pid_combo, 250, -1);
    gtk_grid_attach(GTK_GRID(grid), pid_combo, 1, 0, 1, 1);
    
    GtkWidget *separator = gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_box_pack_start(GTK_BOX(main_vbox), separator, FALSE, FALSE, 5);
    
    info_label = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(info_label), "<span size='small' foreground='gray'>WARNING: Terminating a process will free its memory and resources</span>");
    gtk_label_set_xalign(GTK_LABEL(info_label), 0.0);
    gtk_box_pack_start(GTK_BOX(main_vbox), info_label, FALSE, FALSE, 0);
    
    button_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_box_pack_start(GTK_BOX(button_box), gtk_label_new(NULL), TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(main_vbox), button_box, FALSE, FALSE, 10);
    
    terminate_button = gtk_button_new_with_label("Terminate");
    cancel_button = gtk_button_new_with_label("Cancel");
    
    gtk_widget_set_size_request(terminate_button, 80, 35);
    gtk_widget_set_size_request(cancel_button, 80, 35);
    
    g_object_set_data(G_OBJECT(dialog), "pid_combo", pid_combo);
    
    g_signal_connect(terminate_button, "clicked", G_CALLBACK(on_terminate_confirm_clicked), dialog);
    g_signal_connect_swapped(cancel_button, "clicked", G_CALLBACK(gtk_widget_destroy), dialog);
    
    gtk_box_pack_start(GTK_BOX(button_box), terminate_button, FALSE, FALSE, 5);
    gtk_box_pack_start(GTK_BOX(button_box), cancel_button, FALSE, FALSE, 5);
    
    gtk_widget_show_all(dialog);
}

void on_create_dialog_accept(GtkWidget *widget, gpointer data) {
    GtkWidget *dialog = GTK_WIDGET(data);
    const char *task_text = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(task_combo));
    
    const char *priority_text = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(priority_combo));
    int priority = 3;
    if (strstr(priority_text, "1 -") != NULL) priority = 1;
    else if (strstr(priority_text, "2 -") != NULL) priority = 2;
    else if (strstr(priority_text, "3 -") != NULL) priority = 3;
    else if (strstr(priority_text, "4 -") != NULL) priority = 4;
    else if (strstr(priority_text, "5 -") != NULL) priority = 5;
    
    int burstTime = atoi(gtk_entry_get_text(GTK_ENTRY(burst_entry)));
    int memoryRequired = atoi(gtk_entry_get_text(GTK_ENTRY(memory_entry)));
    
    char name[30];
    if (strcmp(task_text, "Ambulance Dispatch") == 0) {
        strcpy(name, "Ambulance Dispatch");
    } else if (strcmp(task_text, "Police Unit") == 0) {
        strcpy(name, "Police Unit");
    } else {
        strcpy(name, "Fire Brigade");
    }
    
    if (priority < 1 || priority > 5) {
        show_error_dialog("Priority must be between 1 and 5");
        return;
    }
    
    if (burstTime <= 0 || burstTime > 1000) {
        show_error_dialog("Burst time must be between 1 and 1000 milliseconds");
        return;
    }
    
    if (memoryRequired <= 0 || memoryRequired > 1024) {
        show_error_dialog("Memory required must be between 1 and 1024 KB");
        return;
    }
    
    add_process_to_table(next_pid, name, "NEW", priority, burstTime);
    
    char log_entry[100];
    sprintf(log_entry, "Process %d (%s) created - state: NEW", next_pid, name);
    log_event_to_file(log_entry);
    
    next_pid++;
    
    gtk_widget_destroy(dialog);
    create_dialog = NULL;
}

void on_create_dialog_cancel(GtkWidget *widget, gpointer data) {
    GtkWidget *dialog = GTK_WIDGET(data);
    gtk_widget_destroy(dialog);
    create_dialog = NULL;
}

void show_create_process_dialog() {
    GtkWidget *content_area_dialog;
    GtkWidget *grid;
    GtkWidget *task_label, *priority_label, *burst_label, *memory_label;
    GtkWidget *info_label;
    GtkWidget *separator;
    GtkWidget *main_vbox;
    GtkWidget *button_box;
    GtkWidget *create_button;
    GtkWidget *cancel_button;
    
    create_dialog = gtk_dialog_new_with_buttons("Create New Emergency Task",
                                                GTK_WINDOW(main_window),
                                                GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
                                                NULL, 0, NULL, NULL);
    
    gtk_window_set_default_size(GTK_WINDOW(create_dialog), 450, 300);
    gtk_window_set_resizable(GTK_WINDOW(create_dialog), FALSE);
    
    content_area_dialog = gtk_dialog_get_content_area(GTK_DIALOG(create_dialog));
    
    main_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 15);
    gtk_container_set_border_width(GTK_CONTAINER(main_vbox), 15);
    gtk_container_add(GTK_CONTAINER(content_area_dialog), main_vbox);
    
    grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 12);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 15);
    gtk_box_pack_start(GTK_BOX(main_vbox), grid, FALSE, FALSE, 0);
    
    task_label = gtk_label_new("Task Type:");
    gtk_widget_set_halign(task_label, GTK_ALIGN_START);
    gtk_grid_attach(GTK_GRID(grid), task_label, 0, 0, 1, 1);
    
    task_combo = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(task_combo), "Ambulance Dispatch");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(task_combo), "Police Unit");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(task_combo), "Fire Brigade");
    gtk_combo_box_set_active(GTK_COMBO_BOX(task_combo), 0);
    gtk_widget_set_size_request(task_combo, 200, -1);
    gtk_grid_attach(GTK_GRID(grid), task_combo, 1, 0, 1, 1);
    
    priority_label = gtk_label_new("Priority:");
    gtk_widget_set_halign(priority_label, GTK_ALIGN_START);
    gtk_grid_attach(GTK_GRID(grid), priority_label, 0, 1, 1, 1);
    
    priority_combo = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(priority_combo), "1 - Critical (Highest)");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(priority_combo), "2 - High");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(priority_combo), "3 - Medium");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(priority_combo), "4 - Low");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(priority_combo), "5 - Minimal (Lowest)");
    gtk_combo_box_set_active(GTK_COMBO_BOX(priority_combo), 2);
    gtk_widget_set_size_request(priority_combo, 200, -1);
    gtk_grid_attach(GTK_GRID(grid), priority_combo, 1, 1, 1, 1);
    
    burst_label = gtk_label_new("Burst Time (ms):");
    gtk_widget_set_halign(burst_label, GTK_ALIGN_START);
    gtk_grid_attach(GTK_GRID(grid), burst_label, 0, 2, 1, 1);
    
    burst_entry = gtk_entry_new();
    gtk_entry_set_text(GTK_ENTRY(burst_entry), "10");
    gtk_widget_set_size_request(burst_entry, 200, -1);
    gtk_grid_attach(GTK_GRID(grid), burst_entry, 1, 2, 1, 1);
    
    memory_label = gtk_label_new("Memory Required (KB):");
    gtk_widget_set_halign(memory_label, GTK_ALIGN_START);
    gtk_grid_attach(GTK_GRID(grid), memory_label, 0, 3, 1, 1);
    
    memory_entry = gtk_entry_new();
    gtk_entry_set_text(GTK_ENTRY(memory_entry), "50");
    gtk_widget_set_size_request(memory_entry, 200, -1);
    gtk_grid_attach(GTK_GRID(grid), memory_entry, 1, 3, 1, 1);
    
    separator = gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_box_pack_start(GTK_BOX(main_vbox), separator, FALSE, FALSE, 5);
    
    info_label = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(info_label), "<span size='small' foreground='gray'>Enter task details for the emergency response system</span>");
    gtk_label_set_xalign(GTK_LABEL(info_label), 0.0);
    gtk_box_pack_start(GTK_BOX(main_vbox), info_label, FALSE, FALSE, 0);
    
    button_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_box_pack_start(GTK_BOX(button_box), gtk_label_new(NULL), TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(main_vbox), button_box, FALSE, FALSE, 10);
    
    create_button = gtk_button_new_with_label("Create");
    cancel_button = gtk_button_new_with_label("Cancel");
    
    gtk_widget_set_size_request(create_button, 80, 35);
    gtk_widget_set_size_request(cancel_button, 80, 35);
    
    g_signal_connect(create_button, "clicked", G_CALLBACK(on_create_dialog_accept), create_dialog);
    g_signal_connect(cancel_button, "clicked", G_CALLBACK(on_create_dialog_cancel), create_dialog);
    
    gtk_box_pack_start(GTK_BOX(button_box), create_button, FALSE, FALSE, 5);
    gtk_box_pack_start(GTK_BOX(button_box), cancel_button, FALSE, FALSE, 5);
    
    gtk_widget_show_all(create_dialog);
}

void onCreateProcess(GtkWidget *widget, gpointer data) {
    show_create_process_dialog();
}

void show_welcome_screen() {
    if (current_screen != NULL) {
        gtk_widget_destroy(current_screen);
    }
    
    current_screen = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    GtkWidget *welcome_label = gtk_label_new(NULL);
    char *welcome_markup = "<span size='x-large' weight='bold'>Welcome to SERC Mini-OS</span>\n\n"
                           "<span>Select an option from the left menu to begin.</span>";
    gtk_label_set_markup(GTK_LABEL(welcome_label), welcome_markup);
    gtk_label_set_justify(GTK_LABEL(welcome_label), GTK_JUSTIFY_CENTER);
    gtk_box_pack_start(GTK_BOX(current_screen), welcome_label, TRUE, TRUE, 0);
    gtk_container_add(GTK_CONTAINER(content_area), current_screen);
    gtk_widget_show_all(content_area);
}

void show_process_management_screen() {
    if (current_screen != NULL) {
        gtk_widget_destroy(current_screen);
    }
    
    current_screen = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_widget_set_hexpand(current_screen, TRUE);
    gtk_widget_set_vexpand(current_screen, TRUE);
    
    GtkWidget *button_bar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_box_pack_start(GTK_BOX(current_screen), button_bar, FALSE, FALSE, 2);
    
    GtkWidget *btn_create = gtk_button_new_with_label("Create New Emergency Task");
    GtkWidget *btn_suspend = gtk_button_new_with_label("Suspend Process");
    GtkWidget *btn_resume = gtk_button_new_with_label("Resume Process");
    GtkWidget *btn_terminate = gtk_button_new_with_label("Terminate Process");
    
    gtk_widget_set_size_request(btn_create, 180, 40);
    gtk_widget_set_size_request(btn_suspend, 150, 40);
    gtk_widget_set_size_request(btn_resume, 150, 40);
    gtk_widget_set_size_request(btn_terminate, 150, 40);
    
    g_signal_connect(btn_create, "clicked", G_CALLBACK(onCreateProcess), NULL);
    g_signal_connect(btn_suspend, "clicked", G_CALLBACK(show_suspend_process_dialog), NULL);
    g_signal_connect(btn_resume, "clicked", G_CALLBACK(show_resume_process_dialog), NULL);
    g_signal_connect(btn_terminate, "clicked", G_CALLBACK(show_terminate_process_dialog), NULL);
    
    gtk_box_pack_start(GTK_BOX(button_bar), btn_create, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(button_bar), btn_suspend, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(button_bar), btn_resume, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(button_bar), btn_terminate, FALSE, FALSE, 0);
    
    GtkWidget *table_label = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(table_label), "<b>Current Processes</b>");
    gtk_label_set_xalign(GTK_LABEL(table_label), 0.0);
    gtk_box_pack_start(GTK_BOX(current_screen), table_label, FALSE, FALSE, 10);
    
    GtkWidget *scrolled_window = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scrolled_window), 
                                   GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_vexpand(scrolled_window, TRUE);
    gtk_box_pack_start(GTK_BOX(current_screen), scrolled_window, TRUE, TRUE, 0);
    
    process_table_view = gtk_tree_view_new();
    
    if (process_list_store == NULL) {
        process_list_store = gtk_list_store_new(5, G_TYPE_INT, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_INT, G_TYPE_INT);
    }
    gtk_tree_view_set_model(GTK_TREE_VIEW(process_table_view), GTK_TREE_MODEL(process_list_store));
    
    GtkCellRenderer *renderer;
    GtkTreeViewColumn *column;
    
    renderer = gtk_cell_renderer_text_new();
    column = gtk_tree_view_column_new_with_attributes("PID", renderer, "text", 0, NULL);
    gtk_tree_view_column_set_min_width(column, 60);
    gtk_tree_view_append_column(GTK_TREE_VIEW(process_table_view), column);
    
    renderer = gtk_cell_renderer_text_new();
    column = gtk_tree_view_column_new_with_attributes("Name", renderer, "text", 1, NULL);
    gtk_tree_view_column_set_min_width(column, 180);
    gtk_tree_view_append_column(GTK_TREE_VIEW(process_table_view), column);
    
    renderer = gtk_cell_renderer_text_new();
    column = gtk_tree_view_column_new_with_attributes("State", renderer, "text", 2, NULL);
    gtk_tree_view_column_set_min_width(column, 100);
    gtk_tree_view_append_column(GTK_TREE_VIEW(process_table_view), column);
    
    renderer = gtk_cell_renderer_text_new();
    column = gtk_tree_view_column_new_with_attributes("Priority", renderer, "text", 3, NULL);
    gtk_tree_view_column_set_min_width(column, 80);
    gtk_tree_view_append_column(GTK_TREE_VIEW(process_table_view), column);
    
    renderer = gtk_cell_renderer_text_new();
    column = gtk_tree_view_column_new_with_attributes("Burst (ms)", renderer, "text", 4, NULL);
    gtk_tree_view_column_set_min_width(column, 90);
    gtk_tree_view_append_column(GTK_TREE_VIEW(process_table_view), column);
    
    gtk_container_add(GTK_CONTAINER(scrolled_window), process_table_view);
    
    gtk_container_add(GTK_CONTAINER(content_area), current_screen);
    gtk_widget_show_all(content_area);
}

void reset_all_buttons() {
    for (int i = 0; i < 6; i++) {
        GtkStyleContext *context = gtk_widget_get_style_context(menu_buttons[i]);
        gtk_style_context_remove_class(context, "active-button");
    }
}

void set_active_button(GtkWidget *button) {
    GtkStyleContext *context = gtk_widget_get_style_context(button);
    gtk_style_context_add_class(context, "active-button");
}

void on_process_management_click(GtkWidget *widget, gpointer data) {
    printf("[GUI] Process Management button clicked\n");
    reset_all_buttons();
    set_active_button(widget);
    show_process_management_screen();
}

void on_cpu_scheduling_click(GtkWidget *widget, gpointer data) {
    printf("[GUI] CPU Scheduling button clicked\n");
    reset_all_buttons();
    set_active_button(widget);
    show_cpu_scheduling_screen();
}

void on_memory_management_click(GtkWidget *widget, gpointer data) {
    printf("[GUI] Memory Management button clicked\n");
    reset_all_buttons();
    set_active_button(widget);
    show_memory_management_screen();
}

void on_deadlock_handling_click(GtkWidget *widget, gpointer data) {
    printf("[GUI] Deadlock Handling button clicked\n");
    reset_all_buttons();
    set_active_button(widget);
    show_deadlock_management_screen();
}

void on_system_logs_click(GtkWidget *widget, gpointer data) {
    printf("[GUI] System Logs button clicked\n");
    reset_all_buttons();
    set_active_button(widget);
    show_system_logs_screen();
}

void on_exit_click(GtkWidget *widget, gpointer data) {
    printf("[GUI] Exit button clicked. Shutting down...\n");
    gtk_main_quit();
}

int main(int argc, char *argv[]) {
    GtkWidget *window;
    GtkWidget *vbox_main;
    GtkWidget *hbox_content;
    GtkWidget *button_box;
    GtkWidget *button_panel;
    GtkWidget *content_panel;
    
    GtkWidget *btn_process;
    GtkWidget *btn_scheduling;
    GtkWidget *btn_memory;
    GtkWidget *btn_deadlock;
    GtkWidget *btn_logs;
    GtkWidget *btn_exit;
    
    GtkCssProvider *css_provider;
    
    gtk_init(&argc, &argv);
    
    window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    main_window = window;
    
    gtk_window_set_title(GTK_WINDOW(window), "SERC Mini-OS - Smart Emergency Response Centre");
    gtk_window_set_default_size(GTK_WINDOW(window), 1100, 700);
    gtk_window_set_position(GTK_WINDOW(window), GTK_WIN_POS_CENTER);
    gtk_window_set_resizable(GTK_WINDOW(window), TRUE);
    
    g_signal_connect(window, "destroy", G_CALLBACK(gtk_main_quit), NULL);
    
    vbox_main = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_container_add(GTK_CONTAINER(window), vbox_main);
    
    GtkWidget *header_label = gtk_label_new(NULL);
    char *header_markup = "<span size='x-large' weight='bold'>SERC Mini-OS</span>\n"
                          "<span size='medium'>Smart Emergency Response Centre</span>";
    gtk_label_set_markup(GTK_LABEL(header_label), header_markup);
    gtk_label_set_justify(GTK_LABEL(header_label), GTK_JUSTIFY_CENTER);
    gtk_box_pack_start(GTK_BOX(vbox_main), header_label, FALSE, FALSE, 20);
    
    GtkWidget *separator = gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_box_pack_start(GTK_BOX(vbox_main), separator, FALSE, FALSE, 10);
    
    hbox_content = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_box_pack_start(GTK_BOX(vbox_main), hbox_content, TRUE, TRUE, 0);
    
    button_panel = gtk_frame_new(NULL);
    gtk_frame_set_shadow_type(GTK_FRAME(button_panel), GTK_SHADOW_ETCHED_IN);
    gtk_widget_set_size_request(button_panel, 220, -1);
    gtk_box_pack_start(GTK_BOX(hbox_content), button_panel, FALSE, FALSE, 10);
    
    button_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_add(GTK_CONTAINER(button_panel), button_box);
    gtk_container_set_border_width(GTK_CONTAINER(button_box), 10);
    
    btn_process = gtk_button_new_with_label("Process Management");
    btn_scheduling = gtk_button_new_with_label("CPU Scheduling");
    btn_memory = gtk_button_new_with_label("Memory Management");
    btn_deadlock = gtk_button_new_with_label("Deadlock Handling");
    btn_logs = gtk_button_new_with_label("System Logs");
    btn_exit = gtk_button_new_with_label("Exit");
    
    menu_buttons[0] = btn_process;
    menu_buttons[1] = btn_scheduling;
    menu_buttons[2] = btn_memory;
    menu_buttons[3] = btn_deadlock;
    menu_buttons[4] = btn_logs;
    menu_buttons[5] = btn_exit;
    
    gtk_widget_set_size_request(btn_process, 180, 40);
    gtk_widget_set_size_request(btn_scheduling, 180, 40);
    gtk_widget_set_size_request(btn_memory, 180, 40);
    gtk_widget_set_size_request(btn_deadlock, 180, 40);
    gtk_widget_set_size_request(btn_logs, 180, 40);
    gtk_widget_set_size_request(btn_exit, 180, 40);
    
    gtk_box_pack_start(GTK_BOX(button_box), btn_process, FALSE, FALSE, 5);
    gtk_box_pack_start(GTK_BOX(button_box), btn_scheduling, FALSE, FALSE, 5);
    gtk_box_pack_start(GTK_BOX(button_box), btn_memory, FALSE, FALSE, 5);
    gtk_box_pack_start(GTK_BOX(button_box), btn_deadlock, FALSE, FALSE, 5);
    gtk_box_pack_start(GTK_BOX(button_box), btn_logs, FALSE, FALSE, 5);
    
    GtkWidget *spacer_expand = gtk_label_new(NULL);
    gtk_box_pack_start(GTK_BOX(button_box), spacer_expand, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(button_box), btn_exit, FALSE, FALSE, 5);
    
    GtkWidget *separator_vert = gtk_separator_new(GTK_ORIENTATION_VERTICAL);
    gtk_box_pack_start(GTK_BOX(hbox_content), separator_vert, FALSE, FALSE, 5);
    
    content_panel = gtk_frame_new(NULL);
    gtk_frame_set_shadow_type(GTK_FRAME(content_panel), GTK_SHADOW_IN);
    gtk_box_pack_start(GTK_BOX(hbox_content), content_panel, TRUE, TRUE, 10);
    
    content_area = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_container_add(GTK_CONTAINER(content_panel), content_area);
    gtk_container_set_border_width(GTK_CONTAINER(content_area), 20);
    gtk_widget_set_vexpand(content_area, TRUE);
    
    show_welcome_screen();
    
    g_signal_connect(btn_process, "clicked", G_CALLBACK(on_process_management_click), NULL);
    g_signal_connect(btn_scheduling, "clicked", G_CALLBACK(on_cpu_scheduling_click), NULL);
    g_signal_connect(btn_memory, "clicked", G_CALLBACK(on_memory_management_click), NULL);
    g_signal_connect(btn_deadlock, "clicked", G_CALLBACK(on_deadlock_handling_click), NULL);
    g_signal_connect(btn_logs, "clicked", G_CALLBACK(on_system_logs_click), NULL);
    g_signal_connect(btn_exit, "clicked", G_CALLBACK(on_exit_click), NULL);
    
    css_provider = gtk_css_provider_new();
    const char *css = 
        "button {"
        "   border-radius: 5px;"
        "   font-weight: bold;"
        "   background-color: #f0f0f0;"
        "   color: black;"
        "}"
        "button:hover {"
        "   background-color: #e0e0e0;"
        "}"
        "button.active-button {"
        "   border-bottom: 3px solid #000000;"
        "}"
        "frame {"
        "   margin: 5px;"
        "   background-color: white;"
        "}"
        "treeview {"
        "   background-color: white;"
        "   color: black;"
        "}"
        "treeview:selected {"
        "   background-color: #e67e22;"
        "   color: white;"
        "}"
        "treeview:selected:focus {"
        "   background-color: #e67e22;"
        "   color: white;"
        "}"
        "treeview:hover {"
        "   background-color: #f5f5f5;"
        "}"
        "textview {"
        "   background-color: white;"
        "   color: black;"
        "}"
        "window {"
        "   background-color: white;"
        "}"
        "label {"
        "   color: black;"
        "}"
        "entry {"
        "   background-color: white;"
        "   color: black;"
        "}";
    
    gtk_css_provider_load_from_data(css_provider, css, -1, NULL);
    gtk_style_context_add_provider_for_screen(gdk_screen_get_default(),
                                               GTK_STYLE_PROVIDER(css_provider),
                                               GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    
    gtk_widget_show_all(window);
    
    printf("\n========================================\n");
    printf("SERC Mini-OS GUI Started\n");
    printf("Scheduling speed: %d ms per burst unit\n", SCHEDULING_SPEED_MS);
    printf("Execution sequence appears FIRST, then results table\n");
    printf("Progress updates on the SAME LINE (inline update)\n");
    printf("No popup after scheduling completes\n");
    printf("========================================\n\n");
    
    gtk_main();
    g_object_unref(css_provider);
    
    return 0;
}