#include <gtk/gtk.h>

GtkWidget *window, *entry, *button, *label;

void greet(GtkButton *btn, gpointer data)
{
    (void)btn;
    (void)data;
    const char *name = gtk_editable_get_text(GTK_EDITABLE(entry));
    if (*name == '\0') {
        gtk_label_set_text(GTK_LABEL(label), "이름을 입력하세요.");
        return;
    }
    char *msg = g_strdup_printf("%s님, 안녕하세요!", name);
    gtk_label_set_text(GTK_LABEL(label), msg);
    g_free(msg);
}

void start(GtkApplication *app, gpointer data)
{
    (void)data;
    window = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(window), "인사하기");
    gtk_window_set_default_size(GTK_WINDOW(window), 330, 156);
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_window_set_child(GTK_WINDOW(window), box);

    entry = gtk_entry_new();
    button = gtk_button_new_with_label("확인");
    label = gtk_label_new("이름을 입력하세요.");
    gtk_box_append(GTK_BOX(box), entry);
    gtk_box_append(GTK_BOX(box), button);
    gtk_box_append(GTK_BOX(box), label);
    g_signal_connect(button, "clicked", G_CALLBACK(greet), NULL);
    gtk_window_present(GTK_WINDOW(window));
}

int main(int argc, char *argv[])
{
    GtkApplication *app = gtk_application_new(NULL, 0);
    g_signal_connect(app, "activate", G_CALLBACK(start), NULL);
    int result = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    return result;
}
