#include "updater.hpp"
#include <cstdio>

int main(int argc,char** argv) {
    QCoreApplication app(argc,argv);
    app.setApplicationVersion("1.3.0");
    using namespace Releases;
    const QByteArray sample="Kascade test bytes";
    const QByteArray sha=QCryptographicHash::hash(sample,QCryptographicHash::Sha256).toHex();
    const auto json=QJsonDocument(QJsonObject{
        {"tag_name","v1.10.0"},{"draft",false},{"prerelease",false},
        {"assets",QJsonArray{QJsonObject{
            {"name",installer},{"browser_download_url",home+"/releases/download/v1.10.0/"+installer},
            {"digest","sha256:"+QString::fromLatin1(sha)},{"size",sample.size()}
        }}}}).toJson(QJsonDocument::Compact);
    const auto asset=parse(json);
    if (asset.version<=QVersionNumber(1,3,0) || !asset.matches(sample) ||
        asset.matches("Kascade test bytez") || asset.matches(sample+"x")) return 1;
    for (const auto& invalid:{QByteArray(json).replace("github.com","example.com"),
            QByteArray(json).replace("sha256:","md5:"),QByteArray(json).replace("\"draft\":false","\"draft\":true"),
            QByteArray(json).replace("v1.10.0","v1.10.0-beta"),QByteArray(json).replace("https:","http:")})
        if (!parse(invalid).version.isNull()) return 2;
    if (allowed(QUrl("http://github.com")) || allowed(QUrl("https://github.com.example.net")) ||
        !allowed(QUrl("https://release-assets.githubusercontent.com"))) return 3;
    std::puts("Release metadata, version ordering, redirect policy and hash rejection passed.");
    if (argc==1) return 0;
    Updater updater;
    updater.check([&](Asset item){
        if (item.version.isNull()) {app.exit(4); return;}
        std::printf("GitHub latest: %s (%lld bytes)\n",qPrintable(item.version.toString()),item.size);
        if (app.arguments().contains("--download")) {
            updater.download(item,[&](const QByteArray& bytes){
                std::printf("Verified bytes: %lld\n",qint64(bytes.size()));
                app.exit(bytes.isEmpty()?5:0);
            });
        } else app.exit();
    });
    return app.exec();
}
