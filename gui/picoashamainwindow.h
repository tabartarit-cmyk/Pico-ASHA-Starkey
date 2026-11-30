#ifndef PICOASHAMAINWINDOW_H
#define PICOASHAMAINWINDOW_H

#include <QMainWindow>
#include <QFrame>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QLabel>
#include <QList>
#include <QComboBox>
#include <QCheckBox>
#include <QGroupBox>
#include <QSpinBox>

#include "remotedevice.h"
#include "pairdialog.h"
#include "asha_comms.hpp"

class PicoAshaMainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit PicoAshaMainWindow(QWidget *parent = nullptr);
    ~PicoAshaMainWindow();

    QFrame* remoteFrame() const;
    void appendLog(QString const& logLine);

    RemoteDevice* addRemote(uint16_t connID, const asha::comm::RemoteInfo* remote = nullptr);
    RemoteDevice* addRemote(asha::comm::RemoteInfo const& remote);
    void removeRemote(uint16_t connID);
    void removeRemotes();

    void setRemoteOrder();

    RemoteDevice* getRemote(uint16_t connID);

    void onSerialConnected(bool connected);

    void setCmdBtnsEnabled(bool enabled);
    void setUSBWidgetsEnabled(bool enabled);

    void setPicoAshaVerStr(QString const& version);
    void setConnectionsAllowed(bool allowed);
    void setAudioStreamingEnabled(bool enabled);
    void setUSBInfo(asha::comm::USBInfo const& usb_info);
    void setUSBSettingsBtnState();

    void setHciActionBtnStart(bool enabled);
    void setHciActionBtnStop(bool enabled);
    void setHciLogPath(QString const& path);
    QString hciLogPath() const;
    // Ouvre la fenêtre "Enregistrer sous" ; renvoie le chemin choisi (vide si annulé)
    QString askHciLogPath();
    void setHciBrowseEnabled(bool enabled);

    // Nombre d'appareils auditifs actuellement connectés
    int connectedRemoteCount() const;

    void onAdPacketReceived(asha::comm::AdvertisingPacket const& ad_pkt);

public slots:
    void onPairDialogAcceptedRejected();

signals:
    void hciLogActionBtnClicked();
    void cmdRestartBtnClicked();
    void cmdConnAllowedBtnClicked(bool allowed);
    void cmdStreamingEnabledBtnClicked(bool enabled);
    void cmdRemoveBondBtnClicked();
    void usbSettingsBtnClicked(asha::comm::USBInfo const& usb_info);
    void pairWithAddress(QByteArray const& addr, uint8_t addr_type);

private:
    // Les cinq réglages de volume sont liés :
    //   Maximum Output Level = Digital Attenuation Below - Min Volume   (0 ou plus)
    //   Reference Test Gain  = Max Volume - Digital Attenuation Below   (0 ou plus)
    // et Min Volume <= Digital Attenuation Below <= Max Volume.
    enum class UsbField { MinVol, MaxVol, DigThr, MaxOut, RefGain };
    void onUsbFieldEdited(UsbField field);
    void setUsbVolumeFields(int minVol, int maxVol, int digThr);
    // Mode Debug : affiche ou masque les commandes, le journal HCI et le terminal
    void setDebugMode(bool enabled, bool resizeWindow);

    QWidget* m_mainWidget;
    QFrame* m_remoteFrame;
    QPlainTextEdit* m_logWidget;
    QLabel* m_serialConnectedStatus;
    QList<RemoteDevice*> m_remotes;

    QCheckBox* m_debugCheck;
    QGroupBox* m_cmdGroup;
    QGroupBox* m_hciGroup;

    QPushButton* m_cmdRestartBtn;
    QPushButton* m_cmdConnAllowedBtn;
    QPushButton* m_cmdStreamingEnabledBtn;
    QPushButton* m_cmdRemoveBondBtn;

    QComboBox*   m_USBUacCombo;     // choix UAC2 / UAC1
    QSpinBox*    m_USBVolMinSpin;
    QSpinBox*    m_USBVolMaxSpin;
    QSpinBox*    m_USBDigThrSpin;
    QSpinBox*    m_USBOsplSpin;
    QSpinBox*    m_USBRefGainSpin;
    bool         m_syncingUsb = false;   // évite les boucles lors de la mise à jour des champs
    QPushButton* m_USBSettingsBtn;

    QPushButton* m_hciActionBtn;
    QLabel* m_hciPathLbl;
    QPushButton* m_hciBrowseBtn;
    QString m_hciLogPath;

    PairDialog* m_currPairDlg;

    bool m_serialConnected;
    bool m_connectionsAllowed;
    bool m_streamingEnabled;

    asha::comm::USBInfo m_usbInfo{};
    asha::comm::USBInfo fromUsbWidgets();
};

#endif // PICOASHAMAINWINDOW_H
