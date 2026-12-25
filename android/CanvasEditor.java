package local.gu440.clock;
import android.app.Activity;
import android.content.Intent;
import android.net.Uri;
import android.nfc.*;
import android.nfc.tech.Ndef;
import android.os.Bundle;
import android.util.Base64;
import android.webkit.*;
import android.widget.FrameLayout;
import java.nio.ByteBuffer;
import java.util.*;
import org.json.JSONObject;

public final class CanvasEditor extends Activity implements NfcAdapter.ReaderCallback {
    WebView page;
    NfcAdapter nfc;
    ValueCallback<Uri[]> picker;
    volatile Transfer current;
    static final class Transfer {
        final byte[][] data;
        byte[] id;
        int next;
        boolean sync, sent;
        Transfer(String input) {
            sync=input.isEmpty();
            String[] parts=input.split(",");
            if(parts.length<1||parts.length>8) throw new IllegalArgumentException();
            data=new byte[parts.length][700];
            if(!sync) for(int i=0;i<parts.length;i++){
                data[i]=Base64.decode(parts[i],Base64.NO_WRAP);
                if(data[i].length!=700)throw new IllegalArgumentException();
            }
        }
    }
    public final class Bridge {
        @JavascriptInterface public void send(String s){
            runOnUiThread(()->{
                if(current!=null)return;
                try{
                    if(nfc==null||!nfc.isEnabled())throw new Exception("请先开启 NFC");
                    current=new Transfer(s);
                    nfc.enableReaderMode(CanvasEditor.this,CanvasEditor.this,
                        NfcAdapter.FLAG_READER_NFC_A|NfcAdapter.FLAG_READER_NO_PLATFORM_SOUNDS,null);
                }catch(Exception e){end("无法开始传输。"+e.getMessage());}
            });
        }
        @JavascriptInterface public void save(String s){
            if(s.length()<250000)getPreferences(MODE_PRIVATE).edit().putString("draft",s).apply();
        }
        @JavascriptInterface public String load(){return getPreferences(MODE_PRIVATE).getString("draft","null");}
        @JavascriptInterface public void stop(){runOnUiThread(()->end("已取消，重新写入同一画面可以续传。"));}
    }
    @Override public void onCreate(Bundle b){
        super.onCreate(b);
        nfc=NfcAdapter.getDefaultAdapter(this);
        FrameLayout root=new FrameLayout(this);root.setFitsSystemWindows(true);
        page=new WebView(this);root.addView(page);setContentView(root);
        WebSettings s=page.getSettings();
        s.setJavaScriptEnabled(true);s.setAllowFileAccess(false);s.setAllowContentAccess(false);
        s.setBlockNetworkLoads(true);
        page.setWebViewClient(new WebViewClient(){
            @Override public boolean shouldOverrideUrlLoading(WebView w,String url){return true;}
            @Override public boolean shouldOverrideUrlLoading(WebView w,WebResourceRequest req){return true;}
        });
        page.setWebChromeClient(new WebChromeClient(){
            @Override public boolean onShowFileChooser(WebView w,ValueCallback<Uri[]> cb,FileChooserParams p){
                if(picker!=null)picker.onReceiveValue(null);
                picker=cb;
                try{
                    startActivityForResult(new Intent(Intent.ACTION_GET_CONTENT).addCategory(Intent.CATEGORY_OPENABLE).setType("image/*"),7);
                }catch(Exception e){picker=null;cb.onReceiveValue(null);}
                return true;
            }
        });
        page.addJavascriptInterface(new Bridge(),"GuTag");
        page.loadUrl("file:///android_asset/editor.html");
    }
    @Override protected void onActivityResult(int code,int result,Intent intent){
        super.onActivityResult(code,result,intent);
        if(code==7&&picker!=null){
            picker.onReceiveValue(WebChromeClient.FileChooserParams.parseResult(result,intent));picker=null;
        }
    }
    void notice(boolean done,String text){
        page.evaluateJavascript("nativeResult("+done+","+JSONObject.quote(text)+")",null);
    }
    void end(String text){
        current=null;
        if(nfc!=null)nfc.disableReaderMode(this);
        notice(true,text);
    }
    static byte[] read(Ndef d) throws Exception{
        NdefMessage m=d.getNdefMessage();
        if(m==null||m.getRecords().length==0||m.getRecords()[0].getTnf()==NdefRecord.TNF_EMPTY)return null;
        if(m.getRecords().length!=1||!Clock.TYPE.equals(m.getRecords()[0].toMimeType()))
            throw new Exception("检测到其他 NFC 内容，已停止写入");
        return m.getRecords()[0].getPayload();
    }
    static boolean matches(byte[] p,byte[] body,int part){
        if(p==null||p.length!=712||p[0]!=71||p[1]!=2||(p[5]&127)!=part)return false;
        for(int i=0;i<700;i++)if(p[10+i]!=body[i])return false;
        byte[] copy=p.clone();copy[5]&=127;
        return Clock.crc(copy)==(ByteBuffer.wrap(p).getShort(710)&65535);
    }
    @Override public synchronized void onTagDiscovered(Tag tag){
        Transfer t=current;if(t==null)return;
        try(Ndef d=Ndef.get(tag)){
            if(d==null||!Ndef.NFC_FORUM_TYPE_2.equals(d.getType())||d.getMaxSize()<741||d.getMaxSize()>900||!d.isWritable())
                throw new Exception("请选择已初始化的 GU440");
            if(t.id==null)t.id=tag.getId();
            if(!Arrays.equals(t.id,tag.getId()))throw new Exception("请继续使用同一张价签");
            d.connect();
            byte[] old=read(d);
            int i=old!=null&&old.length==712?old[5]&127:127;
            if((!t.sync&&i<t.data.length||t.sync&&t.sent&&i==8)&&matches(old,t.data[t.sync?0:i],i)){
                if(t.sent&&(old[5]&128)==0)throw new Exception("尚未收到价签确认，移开 5 秒再碰");
                t.next=(old[5]&128)==0?0:(t.sync?1:i+1);
                if(!t.sent&&t.next==t.data.length)t.next=0;
            }
            if(t.next==t.data.length){
                runOnUiThread(()->{if(current==t)end(t.sync?"价签已确认校时。":"全部分包已确认，钟面已保存，请等待全刷。");});
                return;
            }
            int part=t.sync?8:t.next;
            byte[] p=new byte[712];p[0]=71;p[1]=2;p[5]=(byte)part;
            Calendar time=Calendar.getInstance();time.setTimeInMillis(System.currentTimeMillis()+2000);
            p[2]=(byte)time.get(Calendar.HOUR_OF_DAY);p[3]=(byte)time.get(Calendar.MINUTE);p[4]=(byte)time.get(Calendar.SECOND);
            ByteBuffer.wrap(p).putInt(6,(int)(time.getTimeInMillis()/1000));
            System.arraycopy(t.data[t.next],0,p,10,700);
            ByteBuffer.wrap(p).putShort(710,(short)Clock.crc(p));
            if(current!=t)return;
            d.writeNdefMessage(new NdefMessage(NdefRecord.createMime(Clock.TYPE,p)));
            if(!matches(read(d),t.data[t.next],part))throw new Exception("标签回读不一致，请重新贴近");
            t.sent=true;
            String msg="已写 "+(t.next+1)+" / "+t.data.length+" 包。请移开 4 秒，再碰一次"+(t.next+1==t.data.length?"确认保存。":"继续。");
            runOnUiThread(()->{if(current==t)notice(false,msg);});
        }catch(Exception e){runOnUiThread(()->{if(current==t)notice(false,"请移开再碰。"+e.getMessage());});}
    }
    @Override protected void onPause(){
        if(current!=null)end("已暂停，写入同一画面可续传。");
        super.onPause();
    }
}
