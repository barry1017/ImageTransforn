#include "imagetransform.h"
#include <QColor>
#include <QTransform>
#include <QResizeEvent>
#include <Qt>

ImageTransform::ImageTransform(QWidget *parent)
    : QWidget(parent)
{
    setWindowTitle(QStringLiteral("幾何轉換"));
    resize(800, 520);

    mainLayout = new QHBoxLayout(this);
    leftLayout = new QVBoxLayout();

    mirrorGroup = new QGroupBox(QStringLiteral("鏡射"), this);
    groupLayout = new QVBoxLayout(mirrorGroup);

    hCheckBox = new QCheckBox(QStringLiteral("水平鏡射"), mirrorGroup);
    vCheckBox = new QCheckBox(QStringLiteral("垂直鏡射"), mirrorGroup);

    groupLayout->addWidget(hCheckBox);
    groupLayout->addWidget(vCheckBox);
    leftLayout->addWidget(mirrorGroup);

    QGroupBox *rotateGroup = new QGroupBox(QStringLiteral("旋轉角度"), this);
    QVBoxLayout *rotateLayout = new QVBoxLayout(rotateGroup);

    rotateDial = new QDial(rotateGroup);
    rotateDial->setRange(-180, 180);
    rotateDial->setWrapping(true);
    rotateDial->setNotchesVisible(true);
    rotateDial->setValue(0);

    angleSpinBox = new QSpinBox(rotateGroup);
    angleSpinBox->setRange(-180, 180);
    angleSpinBox->setSuffix(QStringLiteral("°"));
    angleSpinBox->setValue(0);

    rotateLayout->addWidget(rotateDial);
    rotateLayout->addWidget(angleSpinBox);
    leftLayout->addWidget(rotateGroup);

    resetButton = new QPushButton(QStringLiteral("重設轉換"), this);
    leftLayout->addWidget(resetButton);
    leftLayout->addStretch();

    mainLayout->addLayout(leftLayout, 0);

    inWin = new QLabel(this);
    inWin->setAlignment(Qt::AlignCenter);
    inWin->setMinimumSize(300, 200);
    inWin->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    QPixmap initPixmap(300, 200);
    initPixmap.fill(QColor(255, 255, 255));
    rawPixmap = initPixmap;
    inWin->setPixmap(rawPixmap);

    mainLayout->addWidget(inWin, 1);

    // 旋鈕與數值框雙向同步（避免遞迴觸發）
    connect(rotateDial, &QDial::valueChanged, this, [this](int val) {
        if (angleSpinBox->value() != val) {
            angleSpinBox->setValue(val);
        }
        onTransformChanged();
    });

    connect(angleSpinBox, &QSpinBox::valueChanged, this, [this](int val) {
        if (rotateDial->value() != val) {
            rotateDial->setValue(val);
        }
        onTransformChanged();
    });

    connect(hCheckBox, &QCheckBox::toggled, this, &ImageTransform::onTransformChanged);
    connect(vCheckBox, &QCheckBox::toggled, this, &ImageTransform::onTransformChanged);
    connect(resetButton, &QPushButton::clicked, this, &ImageTransform::resetTransform);
}

void ImageTransform::setImage(const QImage &img)
{
    if (img.isNull()) {
        return;
    }

    srcImg = img; // 設定唯讀原圖基準

    // 重設控制項不觸發多餘中途重算
    const QSignalBlocker b1(hCheckBox);
    const QSignalBlocker b2(vCheckBox);
    const QSignalBlocker b3(rotateDial);
    const QSignalBlocker b4(angleSpinBox);

    hCheckBox->setChecked(false);
    vCheckBox->setChecked(false);
    rotateDial->setValue(0);
    angleSpinBox->setValue(0);

    applyTransform();
}

void ImageTransform::resetTransform()
{
    if (srcImg.isNull()) {
        return;
    }

    const QSignalBlocker b1(hCheckBox);
    const QSignalBlocker b2(vCheckBox);
    const QSignalBlocker b3(rotateDial);
    const QSignalBlocker b4(angleSpinBox);

    hCheckBox->setChecked(false);
    vCheckBox->setChecked(false);
    rotateDial->setValue(0);
    angleSpinBox->setValue(0);

    applyTransform();
}

QImage ImageTransform::resultImage() const
{
    if (!dsImg.isNull()) {
        return dsImg;
    }
    return srcImg;
}

void ImageTransform::onTransformChanged()
{
    if (srcImg.isNull()) {
        return;
    }
    applyTransform();
}

void ImageTransform::applyTransform()
{
    if (srcImg.isNull()) {
        return;
    }

    // 每次皆以唯讀 srcImg 為起點運算，避免覆寫原圖或累積失真
    Qt::Orientations flipDirs;
    if (hCheckBox->isChecked()) {
        flipDirs |= Qt::Horizontal;
    }
    if (vCheckBox->isChecked()) {
        flipDirs |= Qt::Vertical;
    }

    QImage working = srcImg;
    if (flipDirs != Qt::Orientations{}) {
        working = working.flipped(flipDirs);
    }

    const int angle = angleSpinBox->value();
    if (angle != 0) {
        QTransform transform;
        transform.rotate(static_cast<qreal>(angle));
        working = working.transformed(transform, Qt::SmoothTransformation);
    }

    dsImg = working;
    rawPixmap = QPixmap::fromImage(dsImg);
    updatePreview();
}

void ImageTransform::updatePreview()
{
    if (rawPixmap.isNull() || !inWin) {
        return;
    }

    const QSize targetSize = inWin->size();
    if (targetSize.width() <= 0 || targetSize.height() <= 0) {
        return;
    }

    // 維持寬高比縮放，避免旋轉或視窗縮放時拉伸變形
    QPixmap scaled = rawPixmap.scaled(
        targetSize,
        Qt::KeepAspectRatio,
        Qt::SmoothTransformation
        );
    inWin->setPixmap(scaled);
}

void ImageTransform::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    updatePreview();
}