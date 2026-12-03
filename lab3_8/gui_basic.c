#include <gtk/gtk.h>

// 버튼 클릭 시 호출되는 콜백 함수
static void on_button_clicked(GtkWidget *widget, gpointer data) {
    GtkWidget **widgets = (GtkWidget **)data;
    GtkEntry *entry = GTK_ENTRY(widgets[0]);
    GtkLabel *label = GTK_LABEL(widgets[1]);

    const gchar *text = gtk_entry_get_text(entry);
    gchar *msg = g_strdup_printf("입력된 메시지: %s", text);
    gtk_label_set_text(label, msg);
    g_free(msg);
}

int main(int argc, char *argv[]) {
    gtk_init(&argc, &argv);

    // 1. 메인 윈도우 생성 및 설정
    GtkWidget *window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(window), "Lab 3-8: GTK+ 기본 GUI 실습");
    gtk_window_set_default_size(GTK_WINDOW(window), 360, 180);
    gtk_container_set_border_width(GTK_CONTAINER(window), 15);
    g_signal_connect(window, "destroy", G_CALLBACK(gtk_main_quit), NULL);

    // 2. 수직 배치 컨테이너(Box) 생성
    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_add(GTK_CONTAINER(window), vbox);

    // 3. 안내 라벨, 텍스트 입력창(Entry), 버튼(Button) 생성 및 배치
    GtkWidget *label = gtk_label_new("아래 입력창에 텍스트를 입력하고 버튼을 누르세요.");
    GtkWidget *entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(entry), "여기에 텍스트 입력...");
    GtkWidget *button = gtk_button_new_with_label("메시지 출력");

    gtk_box_pack_start(GTK_BOX(vbox), label, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(vbox), entry, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(vbox), button, FALSE, FALSE, 0);

    // 4. 버튼 클릭 시그널 연결
    GtkWidget *widgets[2] = {entry, label};
    g_signal_connect(button, "clicked", G_CALLBACK(on_button_clicked), widgets);

    // 5. 모든 위젯 표시 및 메인 이벤트 루프 실행
    gtk_widget_show_all(window);
    gtk_main();

    return 0;
}
