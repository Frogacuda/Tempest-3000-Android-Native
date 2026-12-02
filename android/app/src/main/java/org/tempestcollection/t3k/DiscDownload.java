package org.tempestcollection.t3k;

import java.io.*;
import java.net.*;
import java.util.function.BooleanSupplier;

/** HTTPS transport only; accepts no bundled sources and never logs signed URLs. */
final class DiscDownload {
    interface Progress { void update(long bytes, long total); }
    static URL url(String value) throws IOException {
        URL url = new URL(value.trim());
        if (!"https".equalsIgnoreCase(url.getProtocol()) || url.getHost().isEmpty()
                || url.getUserInfo() != null) throw new IOException("Enter an HTTPS download URL");
        return url;
    }
    static void copy(InputStream input, OutputStream output, long total,
                     BooleanSupplier cancelled, Progress progress) throws IOException {
        byte[] buffer = new byte[65536]; long count = 0; int n;
        while ((n = input.read(buffer)) != -1) {
            if (cancelled.getAsBoolean()) throw new IOException("Download cancelled");
            count += n;
            if (count > 8L*1024*1024*1024) throw new IOException("Image exceeds 8 GiB limit");
            output.write(buffer, 0, n); progress.update(count, total);
        }
        if (cancelled.getAsBoolean()) throw new IOException("Download cancelled");
        if (count == 0 || (total >= 0 && count != total)) throw new IOException("Incomplete download");
    }
    static void fetch(String source, File file, BooleanSupplier cancelled, Progress progress) throws IOException {
        URL current = url(source); boolean complete = false;
        try {
            for (int redirects = 0; redirects <= 8; redirects++) {
                if (cancelled.getAsBoolean()) throw new IOException("Download cancelled");
                HttpURLConnection connection = (HttpURLConnection)current.openConnection();
                connection.setInstanceFollowRedirects(false);
                connection.setConnectTimeout(15000); connection.setReadTimeout(15000);
                connection.setRequestProperty("Accept-Encoding", "identity");
                try {
                    int status = connection.getResponseCode();
                    if (status == 301 || status == 302 || status == 303 || status == 307 || status == 308) {
                        String location = connection.getHeaderField("Location");
                        if (location == null) throw new IOException("Redirect has no destination");
                        current = url(new URL(current, location).toExternalForm()); continue;
                    }
                    if (status != 200) throw new IOException("Download server returned HTTP " + status);
                    long total = connection.getContentLengthLong();
                    if (total > 8L*1024*1024*1024) throw new IOException("Image exceeds 8 GiB limit");
                    progress.update(0,total);
                    try (InputStream input = connection.getInputStream(); OutputStream output = new FileOutputStream(file)) {
                        copy(input,output,total,cancelled,progress);
                    }
                    complete = true; return;
                } finally { connection.disconnect(); }
            }
            throw new IOException("Too many download redirects");
        } finally { if (!complete) file.delete(); }
    }
}
