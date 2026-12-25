package local.gu440.clock;
import android.app.Activity;
import android.graphics.*;
import android.graphics.drawable.GradientDrawable;
import android.nfc.*;
import android.nfc.tech.Ndef;
import android.os.Bundle;
import android.text.*;
import android.view.*;
import android.widget.*;
import java.util.*;
import java.util.concurrent.atomic.AtomicBoolean;
import java.nio.ByteBuffer;

public final class Clock extends Activity implements NfcAdapter.ReaderCallback {
    static final String TYPE="application/x-gu440";
    static final int INK=0xff192e28, ACCENT=0xffac362a;
    NfcAdapter nfc;
    LinearLayout page;
    TextView status;
    EditText note;
    CheckBox red,keep;
    ImageView preview;
    Button send;
    volatile byte[] pending;
    final AtomicBoolean armed=new AtomicBoolean(false);
    int dp(int n){return Math.round(n*getResources().getDisplayMetrics().density);}
    TextView label(String s,int size,int color){
        TextView t=new TextView(this);
        t.setText(s); t.setTextSize(size);t.setTextColor(color);
        t.setPadding(0,dp(9),0,dp(9));page.addView(t);return t;
    }
    GradientDrawable background(int color){
        GradientDrawable d=new GradientDrawable();d.setColor(color);d.setCornerRadius(dp(10));return d;
    }
    @Override public void onCreate(Bundle state){
        super.onCreate(state);
        nfc=NfcAdapter.getDefaultAdapter(this);
        ScrollView root=new ScrollView(this);
        root.setFitsSystemWindows(true);root.setBackgroundColor(0xfff6f5ef);
        page=new LinearLayout(this);page.setOrientation(LinearLayout.VERTICAL);
        page.setPadding(dp(24),dp(22),dp(24),dp(28));
        root.addView(page);setContentView(root);
        label("GU440    /    2.2″     •     NFC",13,ACCENT).setLetterSpacing(.12f);
        label("纸上时钟",30,INK).setTypeface(Typeface.DEFAULT_BOLD);
        Button edit=new Button(this);
        edit.setText("编辑 Flash 钟面 · 五行文字与底图");
        edit.setBackground(background(INK));edit.setTextColor(Color.WHITE);page.addView(edit,-1,dp(52));
        edit.setOnClickListener(v->startActivity(new android.content.Intent(this,CanvasEditor.class)));
        label("下方为旧版便签，写入会切回旧版布局。画布校时请进入上方编辑器。",13,ACCENT);
        LinearLayout face=new LinearLayout(this);face.setOrientation(LinearLayout.VERTICAL);
        face.setBackground(background(Color.WHITE));face.setPadding(dp(12),0,dp(12),dp(10));
        page.addView(face);
        TextClock time=new TextClock(this);time.setFormat12Hour("HH:mm");time.setFormat24Hour("HH:mm");
        time.setGravity(Gravity.CENTER);time.setTypeface(Typeface.MONOSPACE,Typeface.BOLD);
        time.setTextSize(68);time.setTextColor(INK);face.addView(time);
        View rule=new View(this);rule.setBackgroundColor(INK);face.addView(rule,-1,dp(2));
        preview=new ImageView(this);preview.setAdjustViewBounds(true);
        preview.setScaleType(ImageView.ScaleType.FIT_CENTER);
        face.addView(preview,-1,dp(48));
        label("便签预览  ·  200 × 28",14,INK);
        note=new EditText(this);note.setSingleLine();note.setHint("输入文字，留空清除便签");
        note.setFilters(new InputFilter[]{new InputFilter.LengthFilter(32)});
        note.setTextSize(17);page.addView(note);
        red=new CheckBox(this);red.setText("使用红色文字");page.addView(red);
        red.setOnCheckedChangeListener((v,b)->draw());
        note.addTextChangedListener(new TextWatcher(){
            public void beforeTextChanged(CharSequence s,int a,int b,int c){}
            public void onTextChanged(CharSequence s,int a,int b,int c){}
            public void afterTextChanged(Editable e){draw();}
        });
        keep=new CheckBox(this);keep.setText("只校时，保留价签上的便签");page.addView(keep);
        keep.setOnCheckedChangeListener((v,b)->{
            note.setEnabled(!b);red.setEnabled(!b);
            send.setText(b?"只校时":"校时并写入便签");
        });
        send=new Button(this);send.setText("校时并写入便签");
        send.setBackground(background(INK));send.setTextColor(Color.WHITE);page.addView(send,-1,dp(54));
        status=label("只贴近需要更新的价签。写入会覆盖原有 NFC 内容。",15,ACCENT);
        label("首次校时建立基准。间隔至少 6 小时再校时，时钟会自动补偿走时误差。",14,INK);
        send.setOnClickListener(v->{
            if(armed.getAndSet(false)){finishWrite("已取消");return;}
            if(nfc==null||!nfc.isEnabled()){status.setText("请先打开手机 NFC");return;}
            pending=keep.isChecked()?null:draw();keep.setEnabled(false);note.setEnabled(false);red.setEnabled(false);
            status.setText("请将手机贴近价签，保持不动直到校验完成。");
            send.setText("取消等待");armed.set(true);
            nfc.enableReaderMode(this,this,NfcAdapter.FLAG_READER_NFC_A|NfcAdapter.FLAG_READER_NO_PLATFORM_SOUNDS,null);
        });
        draw();
    }
    byte[] draw(){
        Bitmap img=Bitmap.createBitmap(200,28,Bitmap.Config.ARGB_8888);
        Paint pen=new Paint(Paint.ANTI_ALIAS_FLAG);pen.setTypeface(Typeface.DEFAULT_BOLD);
        pen.setTextAlign(Paint.Align.CENTER);pen.setColor(red.isChecked()?ACCENT:Color.BLACK);
        pen.setTextSize(23);
        String s=note.getText().toString();
        float w=pen.measureText(s);
        if(w>198)pen.setTextSize(23*198/w);
        new Canvas(img).drawText(s,100,14-(pen.ascent()+pen.descent())/2,pen);
        byte[] data=new byte[712];data[0]=71;data[1]=1;data[5]=(byte)(red.isChecked()?1:0);
        for(int y=0;y<28;y++)for(int x=0;x<200;x++){
            boolean ink=Color.alpha(img.getPixel(x,y))>=108;
            if(ink)data[10+y*25+x/8]|=128>>(x%8);
            img.setPixel(x,y,ink?pen.getColor():Color.WHITE);
        }
        preview.setImageBitmap(Bitmap.createScaledBitmap(img,800,112,false));return data;
    }
    static int crc(byte[] p){
        int c=65535;
        for(int i=0;i<710;i++){
            c^=(p[i]&255)<<8;
            for(int j=0;j<8;j++)c=((c<<1)^((c&32768)!=0?4129:0))&65535;
        }
        return c;
    }
    @Override public void onTagDiscovered(Tag tag){
        if(!armed.compareAndSet(true,false))return;
        runOnUiThread(()->{send.setEnabled(false);status.setText("正在写入并回读…");});
        String result;
        try(Ndef d=Ndef.get(tag)){
            if(d==null||!Ndef.NFC_FORUM_TYPE_2.equals(d.getType())||d.getMaxSize()<741||d.getMaxSize()>900)
                throw new Exception("请选择 GU440 的 1K 标签");
            if(!d.isWritable())throw new Exception("此标签只读，请先完成价签初始化");
            d.connect();
            byte[] p;
            if(pending==null){
                NdefMessage old=d.getNdefMessage();
                if(old==null||old.getRecords().length!=1||
                   !TYPE.equals(old.getRecords()[0].toMimeType()))
                    throw new Exception("首次使用请先写入便签");
                p=old.getRecords()[0].getPayload();
                if(p.length!=712||p[0]!=71||p[1]!=1||crc(p)!=(ByteBuffer.wrap(p).getShort(710)&65535))
                    throw new Exception("原便签损坏，请重新写入便签");
            } else p=pending.clone();
            Calendar t=Calendar.getInstance();t.setTimeInMillis(System.currentTimeMillis()+2000);
            p[2]=(byte)t.get(Calendar.HOUR_OF_DAY);p[3]=(byte)t.get(Calendar.MINUTE);p[4]=(byte)t.get(Calendar.SECOND);
            ByteBuffer.wrap(p).putInt(6,(int)(t.getTimeInMillis()/1000));
            ByteBuffer.wrap(p).putShort(710,(short)crc(p));
            NdefMessage msg=new NdefMessage(NdefRecord.createMime(TYPE,p));
            d.writeNdefMessage(msg);
            if(!msg.equals(d.getNdefMessage())) throw new Exception("回读不一致，请重试");
            result="已写入并回读一致。请移开手机，等待墨水屏刷新。";
        }catch(Exception e){result="未完成校验，请移开手机再试。"+e.getMessage();}
        final String text=result;runOnUiThread(()->finishWrite(text));
    }
    void finishWrite(String s){
        if(nfc!=null)nfc.disableReaderMode(this);
        send.setEnabled(true);send.setText("校时并写入便签");
        keep.setEnabled(true);note.setEnabled(!keep.isChecked());red.setEnabled(!keep.isChecked());
        if(keep.isChecked())send.setText("只校时");
        status.setText(s);
    }
    @Override public void onPause(){
        if(armed.getAndSet(false))finishWrite("已取消等待");
        super.onPause();
    }
}

