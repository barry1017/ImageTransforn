#ifndef IMAGETRANSFORM_H
#define IMAGETRANSFORM_H

#include <QWidget>
#include <QLabel>
#include <QGroupBox>
#include <QCheckBox>
#include <QPushButton>
#include <QDial>
#include <QSpinBox>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QImage>
#include <QPixmap>

class ImageTransform : public QWidget
{
    Q_OBJECT

public:
    explicit ImageTransform(QWidget *parent = nullptr);
    ~ImageTransform() override = default;

    void setImage(const QImage &img);
    void resetTransform();
    QImage resultImage() const;

protected:
    void resizeEvent(QResizeEvent *event) override;

private slots:
    void onTransformChanged();

private:
    void applyTransform();
    void updatePreview();

    QLabel      *inWin = nullptr;
    QGroupBox   *mirrorGroup = nullptr;
    QCheckBox   *hCheckBox = nullptr;
    QCheckBox   *vCheckBox = nullptr;
    QPushButton *resetButton = nullptr;
    QDial       *rotateDial = nullptr;
    QSpinBox    *angleSpinBox = nullptr;

    QHBoxLayout *mainLayout = nullptr;
    QVBoxLayout *leftLayout = nullptr;
    QVBoxLayout *groupLayout = nullptr;

    QImage      srcImg;       // 唯讀原始影像基準（不被覆寫）
    QImage      dsImg;        // 最新轉換輸出影像（供預覽與另存使用）
    QPixmap     rawPixmap;    // 尚未依視窗縮放的轉換結果 Pixmap
};

#endif // IMAGETRANSFORM_H