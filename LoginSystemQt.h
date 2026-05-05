#pragma once

#include <QtWidgets/QMainWindow>
#include "ui_LoginSystemQt.h"
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPushButton>
#include <QTableWidget.h>
#include <QLineEdit>

class LoginSystemQt : public QMainWindow
{
    Q_OBJECT

public:
    LoginSystemQt(QWidget *parent = nullptr);
    ~LoginSystemQt();

private:
    struct CourseInfo
    {
        QString name = "";      // 课程信息
        QString teacher = "";   // 教师信息
		QString week = "";      // 上课周次
        QString location = "";  // 上课地点
        QString start2endtime = "";     // 具体时间
    };

private:
    Ui::LoginSystemQtClass ui;
    QNetworkAccessManager* m_networkManager;

    QString username;
    QString password;

	QPushButton* m_loginButton;
	QPushButton* m_downloadScheduleButton;
    QPushButton* m_loadScheduleButton;
    QPushButton* m_LastWeekButton;
    QPushButton* m_NextWeekButton;
	QTableWidget* m_scheduleTableWidget;
    QVector<CourseInfo> m_courseInfoList;
    QLineEdit* lineEdit;
    int CurrentWeek = 1;

    void SendLoginRequest(QString code);
    bool MatchInfo(QString& content);
    void GetWeekInfo(QString& wholeTable);
    void GetFirstInfo(QString& wholeTable);
    void ResetTableForNewWeek();
    void ShowSchedule();
    void showLoginDialog();

private slots:
    void on_Login_ButtonClicked();
	void on_DownloadSchedule_ButtonClicked();
    void on_m_loadScheduleButton_ButtonClicked();
    void on_m_LastWeekButton();
    void on_m_NextWeekButton();
};

