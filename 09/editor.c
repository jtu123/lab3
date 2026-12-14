#include <gtk/gtk.h>

GtkWidget *window, *path, *open_btn, *save, *clear, *status;
GtkTextBuffer *buffer;

void edit(GtkButton *btn, gpointer data)
{
    (void)data;
    const char *name = gtk_editable_get_text(GTK_EDITABLE(path));
    char *text = NULL;
    const char *msg;

    if (GTK_WIDGET(btn) == clear) {
        gtk_text_buffer_set_text(buffer, "", 0);
        gtk_editable_set_text(GTK_EDITABLE(path), "");
        msg = "새 문서";
    } else if (!*name) {
        msg = "파일 이름을 입력하세요.";
    } else if (GTK_WIDGET(btn) == open_btn) {
        gsize len;
        if (g_file_get_contents(name, &text, &len, NULL) &&
            g_utf8_validate(text, len, NULL)) {
            gtk_text_buffer_set_text(buffer, text, -1);
            msg = "열기 완료";
        } else {
            msg = "열기 실패";
        }
    } else {
        GtkTextIter start, end;
        gtk_text_buffer_get_bounds(buffer, &start, &end);
        text = gtk_text_buffer_get_text(buffer, &start, &end, FALSE);
        if (g_file_set_contents(name, text, -1, NULL))
            msg = "저장 완료";
        else
            msg = "저장 실패";
    }
    g_free(text);
    gtk_label_set_text(GTK_LABEL(status), msg);
}

void start(GtkApplication *app, gpointer data)
{
    (void)data;
    window = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(window), "파일 편집기");
    gtk_window_set_default_size(GTK_WINDOW(window), 460, 260);
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    GtkWidget *bar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
    gtk_window_set_child(GTK_WINDOW(window), box);
    gtk_box_append(GTK_BOX(box), bar);

    path = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(path), "파일 이름");
    gtk_widget_set_hexpand(path, TRUE);
    clear = gtk_button_new_with_label("새 문서");
    open_btn = gtk_button_new_with_label("열기");
    save = gtk_button_new_with_label("저장");
    gtk_box_append(GTK_BOX(bar), path);
    gtk_box_append(GTK_BOX(bar), clear);
    gtk_box_append(GTK_BOX(bar), open_btn);
    gtk_box_append(GTK_BOX(bar), save);

    GtkWidget *area = gtk_scrolled_window_new();
    GtkWidget *view = gtk_text_view_new();
    buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(view));
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(view), GTK_WRAP_WORD_CHAR);
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(area), view);
    gtk_widget_set_vexpand(area, TRUE);
    gtk_box_append(GTK_BOX(box), area);
    status = gtk_label_new("새 문서");
    gtk_box_append(GTK_BOX(box), status);

    g_signal_connect(clear, "clicked", G_CALLBACK(edit), NULL);
    g_signal_connect(open_btn, "clicked", G_CALLBACK(edit), NULL);
    g_signal_connect(save, "clicked", G_CALLBACK(edit), NULL);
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
