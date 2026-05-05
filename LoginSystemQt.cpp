#include "LoginSystemQt.h"
#include <QJsonObject>
#include<QRandomGenerator>
#include<opencv2/opencv.hpp>
#include<qurl.h>
#include<verifycode.h>
#include <QFile>
#include <QTextStream>
#include"BasicExcel.hpp"

#include <QTableWidget>
#include <QTableWidgetItem>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QVBoxLayout>

#include <QDialog>
#include<qdialogbuttonbox.h>
#include<qformlayout.h>


cv::Mat qByteArrayToMat(const QByteArray& byteArray)
{
    // 将 QByteArray 传递给 imdecode
    cv::Mat mat = cv::imdecode(std::vector<uchar>(byteArray.begin(), byteArray.end()),cv::IMREAD_COLOR);
    return mat;
}

void LoginSystemQt::ResetTableForNewWeek()
{
    // 1. 清空所有内容并移除所有合并（通过重置行列数实现）
    m_scheduleTableWidget->setRowCount(0);
    m_scheduleTableWidget->setColumnCount(0);

    // 2. 重新设置行列数（保持与原表一致）
    m_scheduleTableWidget->setRowCount(15);
    m_scheduleTableWidget->setColumnCount(7);

    // 3. 重新设置表头（垂直表头必须重设，水平表头推荐重设）
    QStringList headers = { "星期一", "星期二", "星期三", "星期四", "星期五", "星期六", "星期日" };
    m_scheduleTableWidget->setHorizontalHeaderLabels(headers);
    QStringList timeSlots = { "8:00-8:45", "8:50-9:35", "9:40-10:25", "10:40-11:25", "11:30-12:15",
                              "12:15-14:00", "14:00-14:45", "14:50-15:35", "15:50-16:35", "16:40-17:25",
                              "17:30-18:15", "19:00-19:45", "19:50-20:35", "20:40-21:25", "21:25-24:00" };
    m_scheduleTableWidget->setVerticalHeaderLabels(timeSlots);
}

void LoginSystemQt::showLoginDialog()
{
    QDialog* dlg = new QDialog(this);
    dlg->setWindowTitle("登录");
    dlg->setModal(true);

    QLineEdit* userEdit = new QLineEdit;
    QLineEdit* pwdEdit = new QLineEdit;
    pwdEdit->setEchoMode(QLineEdit::Password);

    QDialogButtonBox* buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(buttonBox, &QDialogButtonBox::accepted, dlg, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, dlg, &QDialog::reject);

    QFormLayout* layout = new QFormLayout(dlg);
    layout->addRow("账号:", userEdit);
    layout->addRow("密码:", pwdEdit);
    layout->addRow(buttonBox);

    if (dlg->exec() == QDialog::Accepted) 
    {
        username = userEdit->text();
        password = pwdEdit->text();
        
    }
    delete dlg;
}

//只需要找到课程信息和周次
//true表示已经完全配对 无需再次调用
bool LoginSystemQt::MatchInfo(QString &content)
{
    const static QRegularExpression nameRe(R"(^(.*?)<br[/]>)",
        QRegularExpression::CaseInsensitiveOption |
        QRegularExpression::DotMatchesEverythingOption);
    const static QRegularExpression weekRe(R"(<font title=['"]周次\(节次\)['"]>(.*?)</font>)",
        QRegularExpression::CaseInsensitiveOption |
        QRegularExpression::DotMatchesEverythingOption);
    const static QRegularExpression separatorRe(R"(^(.*?)---------------------<br>+(.*)$)",
        QRegularExpression::CaseInsensitiveOption |
        QRegularExpression::DotMatchesEverythingOption);

	QString name, week;

	int count = 0;
    const int maxCount = m_courseInfoList.size();
    bool isMacthFinish = false;
    bool isAllMatch = false;
    do
    {
        QRegularExpressionMatch separatorIt = separatorRe.match(content);
        if (separatorIt.hasMatch())
        {
            QString temp = separatorIt.captured(1);

            QRegularExpressionMatch nameIt = nameRe.match(temp);
            if (nameIt.hasMatch())
            {
                name = nameIt.captured(1);
            }
            QRegularExpressionMatch weekIt = weekRe.match(temp);
            if (weekIt.hasMatch())
            {
                week = weekIt.captured(1);
            }
			content = separatorIt.captured(2);
        }
        else
        {
            QRegularExpressionMatch nameIt = nameRe.match(content);
            if (nameIt.hasMatch())
            {
                name = nameIt.captured(1);
            }
            QRegularExpressionMatch weekIt = weekRe.match(content);
            if (weekIt.hasMatch())
            {
                week = weekIt.captured(1);
            }
            isMacthFinish = true;
        }

        for (auto& it : m_courseInfoList)
        {
			if (name == it.name && week == it.week)
            {
                //说明已经存在了
                break;
            }
            else if (name == it.name)
            {
                it.week = week;
                count++;
				break;
            }
        }

		if (count == maxCount)
        {
            isAllMatch = true;
            break;
        }

  } while (!isMacthFinish);
    return isAllMatch;
}

void LoginSystemQt::SendLoginRequest(QString code)
{
    QByteArray postData;
    postData.append("USERNAME=" + QUrl::toPercentEncoding(username));
    postData.append("&PASSWORD=" + QUrl::toPercentEncoding(password));
    postData.append("&useDogCode=" + QUrl::toPercentEncoding(""));
    postData.append("&RANDOMCODE=" + QUrl::toPercentEncoding(code));

    username = "";
    password = "";

    QString urlStr = "http://202.119.81.113:8080/Logon.do?method=logon";
    QUrl url(urlStr);
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");
    request.setRawHeader("User-Agent",
        "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/147.0.0.0 Safari/537.36 Edg/147.0.0.0");
    QNetworkReply* reply = m_networkManager->post(request, postData);

    connect(reply, &QNetworkReply::finished, this, [this, reply]() 
    {
        if (reply->error() == QNetworkReply::NoError) 
        {
            QByteArray responseData = reply->readAll();
			QUrl responseUrl = reply->url();
            if (responseUrl.path().contains("njlgdx"))
            {
                //说明登录成功
                qDebug() << "登录成功，服务器返回:" << responseData;
                m_downloadScheduleButton->setEnabled(true); // 启用下载课表按钮
            }
            else
            {
                qDebug() << "登录失败，服务器返回:" << responseData;
                m_downloadScheduleButton->setEnabled(false); // 禁用下载课表按钮
            }

        }
        else 
        {
            qDebug() << "登录请求失败:" << reply->errorString();
            m_downloadScheduleButton->setEnabled(false); // 禁用下载课表按钮
            // 登录失败，可能是用户名密码错误、验证码错误等
            // 可以在这里重新获取验证码
        }
        reply->deleteLater();
    });
}

void LoginSystemQt::on_DownloadSchedule_ButtonClicked()
{
	m_downloadScheduleButton->setEnabled(false); // 禁用按钮，防止重复点击
    //下载课表url
    QString urlStr = "http://202.119.81.112:9080/njlgdx/xskb/xskb_list.do?Ves632DSdyV=NEW_XSD_PYGL";
	QUrl url(urlStr);
	QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");
    request.setRawHeader("User-Agent",
        "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/147.0.0.0 Safari/537.36 Edg/147.0.0.0");
    QNetworkReply* reply = m_networkManager->get(request);

    connect(reply, &QNetworkReply::finished, this, [this, reply]()
    {
        if (reply->error() == QNetworkReply::NoError)
        {
            qDebug() << "课表下载成功";
			QFile file("schedule.html");
            if (file.open(QIODevice::WriteOnly | QIODevice::Truncate))
            {
                file.write(reply->readAll());
                file.close();

				m_loadScheduleButton->setEnabled(true); // 启用加载课表按钮
            }
            else 
            {
                // 错误处理
                m_loadScheduleButton->setEnabled(false); // 禁用加载课表按钮
            }

        }
        else
        {
            qDebug() << "课表下载失败:" << reply->errorString();
            m_loadScheduleButton->setEnabled(false); // 禁用加载课表按钮
            // 处理下载失败的情况，例如显示错误消息
        }
        reply->deleteLater();
        m_downloadScheduleButton->setEnabled(true);
		});
}

void LoginSystemQt::ShowSchedule()
{
    static QRegularExpression re(R"((星期[一二三四五六日])\((\d+)-(\d+)小节\))");
    static QRegularExpression weekre1(R"((\d+)-(\d+))");
    static QRegularExpression weekre2(R"(\d+)");
    static QRegularExpression locare(R"([^,]+)");

    for (auto& it : m_courseInfoList)
    {
        QRegularExpressionMatchIterator exprit = re.globalMatch(it.start2endtime);
        QRegularExpressionMatchIterator weekit1 = weekre1.globalMatch(it.week);
		QRegularExpressionMatchIterator weekit2 = weekre2.globalMatch(it.week);
        bool ThisWeekHasCourse = false;
        if (weekit1.hasNext())
        {
            QRegularExpressionMatch weekmatch = weekit1.next();
            int weekfirst = weekmatch.captured(1).toInt();
            int weekend = weekmatch.captured(2).toInt();
            if (CurrentWeek <= weekend && CurrentWeek >= weekfirst)
            {
                ThisWeekHasCourse = true;
            }
        }
		else
        {
            while (weekit2.hasNext())
            {
                QRegularExpressionMatch match = weekit2.next();
                int number = match.captured(0).toInt();  // 当前这个数字
                if (number == CurrentWeek)
                {
                    ThisWeekHasCourse = true;
                    break;
                }

            }
        }

        //每个单元格
        QRegularExpressionMatchIterator loit = locare.globalMatch(it.location);
        while (ThisWeekHasCourse&&exprit.hasNext())
        {
            QRegularExpressionMatch match = exprit.next();
            QString weekday = match.captured(1);   
            int starttime = match.captured(2).toInt()-1; 
            int endtime = match.captured(3).toInt()-1;   
            
            if (starttime >= 5)
            {
                starttime++;
                endtime++;
            }

            int Week = -1;
			if (weekday == "星期一")
                Week = 0;
            else if(weekday == "星期二")
                Week = 1;
            else if(weekday == "星期三")
                Week = 2;
            else if(weekday == "星期四")
                Week = 3;
            else if(weekday == "星期五")
                Week = 4;
            else if(weekday == "星期六")
                Week = 5;
            else if(weekday == "星期日")
                Week = 6;

            QString location;
            if (loit.hasNext())
            {
                QRegularExpressionMatch locamatch = loit.next();
                location = locamatch.captured(0);
            }

			QString Item = it.name + "\n" + it.teacher + "\n" + location;
            QTableWidgetItem *temp = new QTableWidgetItem(Item);
            temp->setTextAlignment(Qt::AlignCenter);      // 居中
            m_scheduleTableWidget->setSpan(starttime , Week, endtime - starttime+1, 1);
            m_scheduleTableWidget->setItem(starttime,Week, temp);
 

            

        }

    }



}

void LoginSystemQt::GetFirstInfo(QString& wholeTable)
{
    //开始匹配内容
    QRegularExpression trRe("<tr[^>]*>(.*?)</tr>",
        QRegularExpression::CaseInsensitiveOption |
        QRegularExpression::DotMatchesEverythingOption);
    // 获取全局匹配迭代器
    QRegularExpressionMatchIterator trIt = trRe.globalMatch(wholeTable);
    int rowIndex = 1;
    while (trIt.hasNext())
    {
        QRegularExpressionMatch trMatch = trIt.next();
        QString rowInner = trMatch.captured(1); // <tr> 和 </tr> 之间的内容（包含所有 <td>）

        // 在这里可以进一步解析这一行中的每个 td（单元格）
        if (rowIndex != 1)
        {
            QRegularExpression tdRe("<td[^>]*>(.*?)</td>",
                QRegularExpression::CaseInsensitiveOption |
                QRegularExpression::DotMatchesEverythingOption);
            QRegularExpressionMatchIterator tdIt = tdRe.globalMatch(rowInner);

			int colIndex = 1;
            CourseInfo courseInfo = {};
            while (tdIt.hasNext())
            {
                QRegularExpressionMatch tdMatch = tdIt.next();
                QString cellContent = tdMatch.captured(1); // <td> 和 </td> 之间的内容

                if (colIndex <= 3 || colIndex >= 9)
                {
                    colIndex++;
                    continue;
                }

                switch (colIndex)
                {
                    case 4:
                    {
                        //课程名称
						courseInfo.name = cellContent;
                        break;
                    }
                    case 5:
                    {
                        //教师信息
						courseInfo.teacher = cellContent;
                        break;
				    }
                    case 6:
                    {
                        //具体时间

						cellContent.replace("</br>", ",");
						courseInfo.start2endtime = cellContent;
                        break;
				    }
                    case 7:
                    {
                        //学分
                        //暂无
                        break;
                    }
                    case 8:
                    {
                        //地点
						courseInfo.location = cellContent;
                        break;
				    }
                    default:
                        break;
                }
                colIndex++;

            }
			m_courseInfoList.append(courseInfo);
        }
        rowIndex++;
    }
}

void LoginSystemQt::GetWeekInfo(QString &wholeTable)
{
    //开始匹配内容,一共7行8列
    QRegularExpression trRe("<tr[^>]*>(.*?)</tr>",
        QRegularExpression::CaseInsensitiveOption |
        QRegularExpression::DotMatchesEverythingOption);

    // 获取全局匹配迭代器
    QRegularExpressionMatchIterator trIt = trRe.globalMatch(wholeTable);
    int rowIndex = 0;
    while (trIt.hasNext())
    {
        QRegularExpressionMatch trMatch = trIt.next();
        QString rowInner = trMatch.captured(1); // <tr> 和 </tr> 之间的内容（包含所有 <td>）

        // 在这里可以进一步解析这一行中的每个 td（单元格）
        if (rowIndex != 0)
        {
            QRegularExpression tdRe("<td[^>]*>(.*?)</td>",
                QRegularExpression::CaseInsensitiveOption |
                QRegularExpression::DotMatchesEverythingOption);
            QRegularExpressionMatchIterator tdIt = tdRe.globalMatch(rowInner);

            while (tdIt.hasNext())
            {
                QRegularExpressionMatch tdMatch = tdIt.next();
                QString cellContent = tdMatch.captured(1); // <td> 和 </td> 之间的内容


                //接下来匹配<div>
                QRegularExpression divRe(R"(<div[^>]*class="kbcontent"\s*>(.*?)</div>)",
                    QRegularExpression::CaseInsensitiveOption |
                    QRegularExpression::DotMatchesEverythingOption);
                QRegularExpressionMatch divIt = divRe.match(cellContent);
                if (divIt.hasMatch())
                {
                    QString content = divIt.captured(1);
                    if (content == "&nbsp")
                        continue;
                    MatchInfo(content);
                }
            }
        }
        rowIndex++;
    }


}

LoginSystemQt::LoginSystemQt(QWidget *parent)
    : QMainWindow(parent)
{
    ui.setupUi(this);
    // 初始化网络管理器，并绑定处理响应的槽函数
    m_networkManager = new QNetworkAccessManager(this);

    // 1. 创建中央部件和主布局
    QWidget* centralWidget = new QWidget(this);
    QHBoxLayout* mainLayout = new QHBoxLayout(centralWidget);

    // 2. 左侧按钮区域
    QWidget* buttonWidget = new QWidget;
    QVBoxLayout* buttonLayout = new QVBoxLayout(buttonWidget);


    //初始化按钮
	m_loginButton = new QPushButton("登录", this);
	connect(m_loginButton, &QPushButton::clicked, this, &LoginSystemQt::on_Login_ButtonClicked);

    m_downloadScheduleButton = new QPushButton("下载课表", this);
    connect(m_downloadScheduleButton, &QPushButton::clicked, this, &LoginSystemQt::on_DownloadSchedule_ButtonClicked);
    //m_downloadScheduleButton->hide();

    m_loadScheduleButton = new QPushButton("解析", this);
    connect(m_loadScheduleButton, &QPushButton::clicked, this, &LoginSystemQt::on_m_loadScheduleButton_ButtonClicked);

    m_LastWeekButton = new QPushButton("上一周", this);
    connect(m_LastWeekButton, &QPushButton::clicked, this, &LoginSystemQt::on_m_LastWeekButton);

    m_NextWeekButton = new QPushButton("下一周", this);
    connect(m_NextWeekButton, &QPushButton::clicked, this, &LoginSystemQt::on_m_NextWeekButton);

    m_downloadScheduleButton->setEnabled(false);
    m_loadScheduleButton->setEnabled(false);
    m_LastWeekButton->setEnabled(false);
    m_NextWeekButton->setEnabled(false);

    buttonLayout->addWidget(m_loginButton);
    buttonLayout->addWidget(m_downloadScheduleButton);
    buttonLayout->addWidget(m_loadScheduleButton);
    buttonLayout->addWidget(m_LastWeekButton);
    buttonLayout->addWidget(m_NextWeekButton);
    buttonLayout->addStretch(); // 把按钮顶到上方

	QString CurrentWeekStr = "第" + QString::number(CurrentWeek) + "周";
    lineEdit = new QLineEdit(CurrentWeekStr, this);
    lineEdit->setEnabled(false);
    buttonLayout->addWidget(lineEdit);

    // 3. 右侧表格
    m_scheduleTableWidget = new QTableWidget;
    ResetTableForNewWeek();

    m_scheduleTableWidget->resizeColumnsToContents();
    m_scheduleTableWidget->resizeRowsToContents();
    m_scheduleTableWidget->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
	m_scheduleTableWidget->verticalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_scheduleTableWidget->setEditTriggers(QAbstractItemView::NoEditTriggers); // 禁止编辑
    m_scheduleTableWidget->setAlternatingRowColors(true);
    

    // 4. 把按钮区和表格加入主布局
    mainLayout->addWidget(buttonWidget, 1);        // stretch factor 1
    mainLayout->addWidget(m_scheduleTableWidget, 4); // stretch factor 4，表格占用更多空间

    setCentralWidget(centralWidget); // 设置中央部件

    resize(800, 600);

    on_m_loadScheduleButton_ButtonClicked();

}

LoginSystemQt::~LoginSystemQt()
{
}

void LoginSystemQt::on_m_LastWeekButton()
{
    if (CurrentWeek > 1)
    {
        CurrentWeek--;
        ResetTableForNewWeek();

		QString CurrentWeekStr = "第" + QString::number(CurrentWeek) + "周";
        lineEdit->setText(CurrentWeekStr);

        ShowSchedule();
    }
}

void LoginSystemQt::on_m_NextWeekButton()
{
    if (CurrentWeek < 20)
    {
        CurrentWeek++;
        ResetTableForNewWeek();

        QString CurrentWeekStr = "第" + QString::number(CurrentWeek) + "周";
        lineEdit->setText(CurrentWeekStr);

        ShowSchedule();
    }
}

void LoginSystemQt::on_Login_ButtonClicked()
{
    showLoginDialog();
    //生成随机数
    double random = QRandomGenerator::global()->generateDouble();
	QString urlStr = "http://202.119.81.113:8080/verifycode.servlet?t=" + QString::number(random);
    //第一次访问并获取验证码
    QUrl url(urlStr);
	QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");
    request.setRawHeader("User-Agent", 
        "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/147.0.0.0 Safari/537.36 Edg/147.0.0.0");
	QNetworkReply* reply = m_networkManager->get(request);

    // 连接 finished 信号，处理返回数据
    connect(reply, &QNetworkReply::finished, this, [this, reply]() 
    {
        if (reply->error() == QNetworkReply::NoError) 
        {
            QByteArray imageData = reply->readAll();
            // 将数据转为mat
            cv::Mat verifycode=qByteArrayToMat(imageData);
			QString qstr=QString::fromStdString(GetCode(verifycode));
            //发送登录请求
            SendLoginRequest(qstr);
        }
        else 
        {
            qDebug() << "连接错误:" << reply->errorString();
        }
        reply->deleteLater(); // 释放 reply 对象
    });

    
}

void LoginSystemQt::on_m_loadScheduleButton_ButtonClicked()
{

    QFile file("schedule.html");
    if (!file.open(QIODevice::ReadOnly))
    {
		m_loadScheduleButton->setEnabled(false);
        m_LastWeekButton->setEnabled(false);
        m_NextWeekButton->setEnabled(false);
        return;
    }
    QByteArray data = file.readAll();
    file.close();
    // 将原始字节数据解码为QString。如果文件是UTF-8编码，使用此方法。
    QString html = QString::fromUtf8(data);

    //使用正则表达式提取第一个表格内容
    QRegularExpression re1(R"(<table\s+[^>]*\bid="dataList"[^>]*>(.*?)</table>)",
        QRegularExpression::CaseInsensitiveOption |
        QRegularExpression::DotMatchesEverythingOption);
    QRegularExpressionMatch match1 = re1.match(html);
    QString wholeTable1;
    if (match1.hasMatch()) 
    {
        wholeTable1 = match1.captured(1);   // 整个 <table>...</table> 字符串
    }
    else 
    {
        qDebug() << "未找到 id=\"dataList\" 的表格";
    }
    GetFirstInfo(wholeTable1);


	//使用正则表达式提取第二个表格内容
    QRegularExpression re2(R"(<table\s+[^>]*\bid="kbtable"[^>]*>(.*?)</table>)",
        QRegularExpression::CaseInsensitiveOption |
        QRegularExpression::DotMatchesEverythingOption);
    QRegularExpressionMatch match2 = re2.match(html);
    QString wholeTable2;
    if (match2.hasMatch()) 
    {
        wholeTable2 = match2.captured(1);   // 整个 <table>...</table> 字符串
    }
    else 
    {
        qDebug() << "未找到 id=\"kbtable\" 的表格";
    }
	GetWeekInfo(wholeTable2);

    m_loadScheduleButton->setEnabled(true);
    m_LastWeekButton->setEnabled(true);
    m_NextWeekButton->setEnabled(true);

    ShowSchedule();

    return;
}


