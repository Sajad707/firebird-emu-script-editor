// Read/replace the Lua source inside a decoded Problem*.xml
#pragma once
#include <QString>

inline bool luaRange(const QString &x, int &from, int &to)
{
    int tag = x.indexOf(QStringLiteral("<sc:script"));
    if(tag < 0) return false;
    from = x.indexOf(QLatin1Char('>'), tag) + 1;
    to = x.indexOf(QStringLiteral("</sc:script>"), from);
    return from > 0 && to >= 0;
}

inline QString luaRead(const QString &x)
{
    int from, to;
    if(!luaRange(x, from, to)) return QString();
    QString s = x.mid(from, to - from);
    if(s.startsWith(QStringLiteral("<![CDATA[")))
        return s.remove(QStringLiteral("<![CDATA[")).remove(QStringLiteral("]]>"));
    return s.replace(QStringLiteral("&lt;"), QStringLiteral("<")).replace(QStringLiteral("&gt;"), QStringLiteral(">"))
            .replace(QStringLiteral("&quot;"), QStringLiteral("\"")).replace(QStringLiteral("&apos;"), QStringLiteral("'"))
            .replace(QStringLiteral("&amp;"), QStringLiteral("&"));
}

inline bool luaWrite(QString &x, QString code)
{
    int from, to;
    if(!luaRange(x, from, to)) return false;
    code.replace(QStringLiteral("]]>"), QStringLiteral("]]]]><![CDATA[>"));
    x.replace(from, to - from, QStringLiteral("<![CDATA[") + code + QStringLiteral("]]>"));
    return true;
}

// Turn the widget of an empty page into a ScriptApp, with the same metadata
// Student Software writes (API level 2.4). The script itself is left empty.
inline bool luaInsert(QString &x, const QString &guid)
{
    const int from = x.indexOf(QStringLiteral("<wdgt "));
    const int to = x.indexOf(QStringLiteral("</wdgt>"), from);
    if(from < 0 || to < 0) return false;
    x.replace(from, to + 7 - from, QStringLiteral(
        "<wdgt xmlns:sc=\"urn:TI.ScriptApp\" type=\"TI.ScriptApp\" ver=\"1.0\">"
        "<sc:mFlags>0</sc:mFlags><sc:value>0</sc:value><sc:cry>0</sc:cry><sc:legal>none</sc:legal>"
        "<sc:schk>false</sc:schk><sc:guid>%1</sc:guid><sc:md>"
        "<sc:mde name=\"_VER\" prop=\"134217728\">1:1</sc:mde>"
        "<sc:mde name=\"TITLE\" prop=\"2147549184\">lua</sc:mde>"
        "<sc:mde name=\"TARAL\" prop=\"134217728\">2:4</sc:mde></sc:md>"
        "<sc:script version=\"33817092\" id=\"0\"></sc:script></wdgt>").arg(guid));
    return true;
}
