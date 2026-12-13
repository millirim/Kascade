#pragma once
#include <QtNetwork/QNetworkAccessManager>
#include <QtNetwork/QNetworkReply>
#include <QtCore/QtCore>
#include <functional>
#include <windows.h>
#include <shellapi.h>

namespace Releases {
inline const QString home="https://github.com/millirim/Kascade";
inline const QString installer="Kascade-Setup-x64.exe";
inline constexpr qint64 maxBytes=64*1024*1024;
struct Asset {
    QVersionNumber version;
    QUrl url;
    QByteArray digest;
    qint64 size=0;
    bool matches(const QByteArray& bytes) const {
        return size>0 && bytes.size()==size &&
            QCryptographicHash::hash(bytes,QCryptographicHash::Sha256).toHex()==digest;
    }
};

inline Asset parse(const QByteArray& json) {
    auto obj=QJsonDocument::fromJson(json).object();
    const auto tag=obj["tag_name"].toString();
    static const QRegularExpression semver(R"(^v[0-9]{1,6}\.[0-9]{1,6}\.[0-9]{1,6}$)");
    static const QRegularExpression hash("^sha256:[0-9a-f]{64}$");
    if (!semver.match(tag).hasMatch() || obj["draft"].toBool(true) ||
        obj["prerelease"].toBool(true)) return {};
    const auto url=home+"/releases/download/"+tag+"/"+installer;
    for (const auto& item:obj["assets"].toArray()) {
        auto a=item.toObject();
        const auto digest=a["digest"].toString();
        const auto size=a["size"].toInteger();
        if (a["name"].toString()==installer && a["browser_download_url"].toString()==url &&
            hash.match(digest).hasMatch() && size>0 && size<=maxBytes)
            return {QVersionNumber::fromString(tag.mid(1)),QUrl(url),digest.mid(7).toLatin1(),size};
    }
    return {};
}

inline bool allowed(const QUrl& url) {
    return url.scheme()=="https" && url.port(443)==443 && url.userInfo().isEmpty() &&
        (url.host()=="github.com" || url.host()=="release-assets.githubusercontent.com" ||
         url.host()=="objects.githubusercontent.com");
}

inline bool installed() {
    QSettings uninstall("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\millirim.Kascade_is1",
                        QSettings::NativeFormat);
    const auto location=uninstall.value("InstallLocation").toString();
    return !location.isEmpty() && QDir(location)==QDir(QCoreApplication::applicationDirPath());
}

class Updater final : public QObject {
    QNetworkAccessManager network;
    using Completion=std::function<void(QByteArray)>;
    void fetch(const QUrl& url,qint64 limit,int redirects,Completion done) {
        QNetworkRequest req(url);
        req.setTransferTimeout(45000);
        req.setAttribute(QNetworkRequest::RedirectPolicyAttribute,QNetworkRequest::ManualRedirectPolicy);
        req.setRawHeader("User-Agent","Kascade/"+QCoreApplication::applicationVersion().toUtf8());
        auto reply=network.get(req);
        if (allowed(url)) {
            connect(reply,&QNetworkReply::downloadProgress,this,[this,limit](qint64 done,qint64 total){
                if (progress && total==limit && total>0) progress(int(100*done/total));
            });
        }
        connect(reply,&QNetworkReply::readyRead,this,[reply,limit]{
            if (reply->bytesAvailable()>limit) reply->abort();
        });
        connect(reply,&QNetworkReply::finished,this,[this,reply,limit,redirects,done]{
            reply->deleteLater();
            const int code=reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            auto next=reply->attribute(QNetworkRequest::RedirectionTargetAttribute).toUrl();
            if (reply->error()==QNetworkReply::NoError && code>=300 && code<400 &&
                redirects>0 && allowed(next)) {
                fetch(next,limit,redirects-1,done);
                return;
            }
            busy=false;
            if (code!=200 || reply->error()!=QNetworkReply::NoError || reply->bytesAvailable()>limit) {
                done({});
                return;
            }
            done(reply->readAll());
        });
    }
public:
    std::function<void(int)> progress;
    bool busy=false;
    void check(std::function<void(Asset)> done) {
        busy=true;
        fetch(QUrl("https://api.github.com/repos/millirim/Kascade/releases/latest"),1024*1024,0,
            [done](const QByteArray& bytes){done(parse(bytes));});
    }
    void download(Asset asset,Completion done) {
        busy=true;
        fetch(asset.url,asset.size,4,[asset,done](const QByteArray& bytes){
            done(asset.matches(bytes)?bytes:QByteArray{});
        });
    }
    static bool install(const Asset& asset,const QByteArray& data) {
        if (!installed() || asset.version<=QVersionNumber::fromString(QCoreApplication::applicationVersion())
            || !asset.matches(data)) return false;
        const auto dir=QStandardPaths::writableLocation(QStandardPaths::CacheLocation)+"/updates";
        if (!QDir().mkpath(dir)) return false;
        const auto path=QDir::toNativeSeparators(dir+"/Kascade-"+asset.version.toString()+".exe");
        QSaveFile file(path);
        if (!file.open(QIODevice::WriteOnly) || file.write(data)!=data.size() || !file.commit()) return false;
        // Preserve the Internet zone so Windows can apply its normal download checks.
        QFile zone(path+":Zone.Identifier");
        const QByteArray mark="[ZoneTransfer]\r\nZoneId=3\r\nHostUrl="+asset.url.toEncoded()+"\r\n";
        if (!zone.open(QIODevice::WriteOnly) || zone.write(mark)!=mark.size() || !zone.flush()) return false;
        zone.close();
        QFile saved(path);
        if (!saved.open(QIODevice::ReadOnly) || saved.size()!=asset.size || !asset.matches(saved.readAll())) return false;
        return reinterpret_cast<INT_PTR>(ShellExecuteW(nullptr,L"open",path.toStdWString().c_str(),
            L"/SILENT /NORESTART /KASCADEUPDATE=1",dir.toStdWString().c_str(),SW_SHOWNORMAL))>32;
    }
};
}
