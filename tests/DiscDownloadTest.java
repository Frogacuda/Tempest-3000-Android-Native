package org.tempestcollection.t3k;
import java.io.*;
import java.util.Arrays;
public final class DiscDownloadTest {
    static void check(boolean value) { if(!value) throw new AssertionError(); }
    static void rejected(String source) throws Exception {
        try { DiscDownload.url(source); throw new AssertionError(source); } catch(IOException expected) { }
    }
    public static void main(String[] args) throws Exception {
        rejected("http://example.com/image"); rejected("file:///image"); rejected("https://user:pass@example.com/image"); rejected("");
        check(DiscDownload.url(" https://example.com/disc%20image.mdf?token=abc ").getHost().equals("example.com"));
        byte[] data=new byte[160001];for(int i=0;i<data.length;i++)data[i]=(byte)i;
        ByteArrayOutputStream output=new ByteArrayOutputStream();long[] latest={0};
        DiscDownload.copy(new ByteArrayInputStream(data),output,data.length,()->false,(n,total)->{check(total==data.length);latest[0]=n;});
        check(Arrays.equals(data,output.toByteArray())&&latest[0]==data.length);
        output.reset();DiscDownload.copy(new ByteArrayInputStream(data),output,-1,()->false,(n,total)->check(total==-1));check(output.size()==data.length);
        for(int mode=0;mode<3;mode++){
            final int which=mode;
            try { DiscDownload.copy(new ByteArrayInputStream(mode==2?new byte[0]:data),new ByteArrayOutputStream(),mode==1?data.length+1:-1,()->which==0,(n,total)->{});throw new AssertionError(); }
            catch(IOException expected) { }
        }
        System.out.println("Disc download: HTTPS validation, exact/unknown-length transfer, progress, cancellation, truncation and empty response passed");
    }
}
