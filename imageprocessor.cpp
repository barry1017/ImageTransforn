#include "imageprocessor.h"
#include "imagetransform.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMenuBar>
#include <QFileDialog>
#include <QMessageBox>
#include <QColor>
#include <QResizeEvent>
#include <QFileInfo>
#include <QDebug>
#include <Qt>

ImageProcessor::ImageProcessor(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("影像處理"));
    resize(680, 460);

    central = new QWidget(this);
    QVBoxLayout *mainLayout = new QVBoxLayout(central);

    QHBoxLayout *buttonBar = new QHBoxLayout();
    openBtn = new QPushButton(QStringLiteral("開啟圖片"), central);
    transformBtn = new QPushButton(QStringLiteral("幾何轉換"), central);
    saveAsBtn = new QPushButton(QStringLiteral("另存新檔"), central);

    buttonBar->addWidget(openBtn);
    buttonBar->addWidget(transformBtn);
    buttonBar->addWidget(saveAsBtn);
    buttonBar->addStretch();

    imgWin = new QLabel(central);
    imgWin->setAlignment(Qt::AlignCenter);
    imgWin->setMinimumSize(300, 200);
    imgWin->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    QPixmap initPixmap(300, 200);
    initPixmap.fill(QColor(255, 255, 255));
    currentPixmap = initPixmap;
    imgWin->setPixmap(currentPixmap);

    mainLayout->addLayout(buttonBar);
    mainLayout->addWidget(imgWin, 1);
    setCentralWidget(central);

    createActions();
    createMenus();
    createToolBars();

    connect(openBtn, &QPushButton::clicked, this, &ImageProcessor::showOpenFile);
    connect(transformBtn, &QPushButton::clicked, this, &ImageProcessor::openTransformWindow);
    connect(saveAsBtn, &QPushButton::clicked, this, &ImageProcessor::saveFileAs);
}

void ImageProcessor::createActions()
{
    openFileAction = new QAction(QStringLiteral("開啟檔案(&O)"), this);
    openFileAction->setShortcut(tr("Ctrl+O"));
    openFileAction->setStatusTip(QStringLiteral("開啟影像檔案"));
    connect(openFileAction, &QAction::triggered, this, &ImageProcessor::showOpenFile);

    transformAction = new QAction(QStringLiteral("幾何轉換(&T)"), this);
    transformAction->setShortcut(tr("Ctrl+T"));
    transformAction->setStatusTip(QStringLiteral("開啟幾何轉換視窗並傳入目前影像"));
    connect(transformAction, &QAction::triggered, this, &ImageProcessor::openTransformWindow);

    saveAsAction = new QAction(QStringLiteral("另存新檔(&A)"), this);
    saveAsAction->setShortcut(tr("Ctrl+Shift+S"));
    saveAsAction->setStatusTip(QStringLiteral("將目前轉換結果另存為新檔案"));
    connect(saveAsAction, &QAction::triggered, this, &ImageProcessor::saveFileAs);

    exitAction = new QAction(QStringLiteral("結束(&Q)"), this);
    exitAction->setShortcut(tr("Ctrl+Q"));
    exitAction->setStatusTip(QStringLiteral("退出程式"));
    connect(exitAction, &QAction::triggered, this, &QMainWindow::close);
}

void ImageProcessor::createMenus()
{
    fileMenu = menuBar()->addMenu(QStringLiteral("檔案(&F)"));
    fileMenu->addAction(openFileAction);
    fileMenu->addAction(saveAsAction);
    fileMenu->addSeparator();
    fileMenu->addAction(exitAction);

    transformMenu = menuBar()->addMenu(QStringLiteral("轉換(&T)"));
    transformMenu->addAction(transformAction);
}

void ImageProcessor::createToolBars()
{
    fileTool = addToolBar(QStringLiteral("file"));
    fileTool->addAction(openFileAction);
    fileTool->addAction(saveAsAction);

    transformTool = addToolBar(QStringLiteral("transform"));
    transformTool->addAction(transformAction);
}

void ImageProcessor::loadFile(const QString &filePath)
{
    qDebug() << "file name:" << filePath;
    QImage loaded;
    if (!loaded.load(filePath)) {
        QMessageBox::warning(this, QStringLiteral("錯誤"), QStringLiteral("無法開啟影像檔案。"));
        return;
    }

    img = loaded;
    filename = filePath;
    currentPixmap = QPixmap::fromImage(img);
    updateMainPreview();

    if (transformWin) {
        transformWin->setImage(img);
    }
}

void ImageProcessor::showOpenFile()
{
    QString selectedFile = QFileDialog::getOpenFileName(
        this,
        QStringLiteral("開啟影像"),
        QStringLiteral("."),
        QStringLiteral("影像檔案 (*.bmp *.png *.jpg *.jpeg);;BMP (*.bmp);;PNG (*.png);;JPEG (*.jpg *.jpeg)")
        );

    if (selectedFile.isEmpty()) {
        return;
    }

    if (img.isNull()) {
        loadFile(selectedFile);
    } else {
        ImageProcessor *newIpWin = new ImageProcessor();
        newIpWin->setAttribute(Qt::WA_DeleteOnClose);
        newIpWin->show();
        newIpWin->loadFile(selectedFile);
    }
}

void ImageProcessor::openTransformWindow()
{
    if (img.isNull()) {
        QMessageBox::information(this, QStringLiteral("提示"), QStringLiteral("請先開啟影像檔案後再進行幾何轉換。"));
        return;
    }

    if (!transformWin) {
        transformWin = new ImageTransform(nullptr);
        transformWin->setAttribute(Qt::WA_DeleteOnClose);
        connect(transformWin, &QObject::destroyed, this, [this]() {
            transformWin = nullptr;
        });
    }

    transformWin->setImage(img);
    transformWin->show();
    transformWin->raise();
    transformWin->activateWindow();
}

void ImageProcessor::saveFileAs()
{
    if (img.isNull()) {
        QMessageBox::information(this, QStringLiteral("提示"), QStringLiteral("目前沒有可儲存的影像。"));
        return;
    }

    QImage toSave = transformWin ? transformWin->resultImage() : img;
    if (toSave.isNull()) {
        QMessageBox::warning(this, QStringLiteral("錯誤"), QStringLiteral("目前沒有有效的轉換影像可儲存。"));
        return;
    }

    QString defaultDir = filename.isEmpty()
                             ? QStringLiteral(".")
                             : QFileInfo(filename).absolutePath();

    QString savePath = QFileDialog::getSaveFileName(
        this,
        QStringLiteral("另存新檔"),
        defaultDir + QStringLiteral("/output.png"),
        QStringLiteral("PNG (*.png);;JPEG (*.jpg *.jpeg);;BMP (*.bmp)")
        );

    if (savePath.isEmpty()) {
        return;
    }

    if (!toSave.save(savePath)) {
        QMessageBox::warning(
            this,
            QStringLiteral("存檔失敗"),
            QStringLiteral("無法將影像寫入指定路徑，請檢查路徑權限或磁碟空間。\n原始檔案仍已完整保留。")
            );
        return;
    }

    QMessageBox::information(this, QStringLiteral("完成"), QStringLiteral("已成功另存新檔，原始檔案維持不變。"));
}

void ImageProcessor::updateMainPreview()
{
    if (currentPixmap.isNull() || !imgWin) {
        return;
    }

    const QSize targetSize = imgWin->size();
    if (targetSize.width() <= 0 || targetSize.height() <= 0) {
        return;
    }

    imgWin->setPixmap(currentPixmap.scaled(
        targetSize,
        Qt::KeepAspectRatio,
        Qt::SmoothTransformation
        ));
}

void ImageProcessor::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    updateMainPreview();
}