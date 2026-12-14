#ifndef IMAGEPROCESSOR_H
#define IMAGEPROCESSOR_H

#include <QMainWindow>
#include <QLabel>
#include <QPushButton>
#include <QWidget>
#include <QMenu>
#include <QToolBar>
#include <QAction>
#include <QImage>
#include <QPixmap>
#include <QString>

class ImageTransform;

class ImageProcessor : public QMainWindow
{
    Q_OBJECT

public:
    explicit ImageProcessor(QWidget *parent = nullptr);
    ~ImageProcessor() override = default;

protected:
    void resizeEvent(QResizeEvent *event) override;

private slots:
    void showOpenFile();
    void openTransformWindow();
    void saveFileAs();

private:
    void createActions();
    void createMenus();
    void createToolBars();
    void loadFile(const QString &filePath);
    void updateMainPreview();

    QWidget     *central = nullptr;
    QLabel      *imgWin = nullptr;
    QPushButton *openBtn = nullptr;
    QPushButton *transformBtn = nullptr;
    QPushButton *saveAsBtn = nullptr;

    QMenu       *fileMenu = nullptr;
    QMenu       *transformMenu = nullptr;
    QToolBar    *fileTool = nullptr;
    QToolBar    *transformTool = nullptr;

    QAction     *openFileAction = nullptr;
    QAction     *transformAction = nullptr;
    QAction     *saveAsAction = nullptr;
    QAction     *exitAction = nullptr;

    QImage      img;                // 唯讀原始影像基準
    QPixmap     currentPixmap;    // 主視窗預覽快取
    QString     filename;           // 原始檔案路徑（不直接覆寫）

    ImageTransform *transformWin = nullptr;
};

#endif // IMAGEPROCESSOR_H