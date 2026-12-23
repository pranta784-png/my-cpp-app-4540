package com.cpprunner.app;

import android.graphics.Color;
import android.graphics.Typeface;
import android.os.Bundle;
import android.text.InputType;
import android.view.Gravity;
import android.view.KeyEvent;
import android.view.inputmethod.EditorInfo;
import android.widget.Button;
import android.widget.EditText;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;
import androidx.appcompat.app.AppCompatActivity;
import java.util.concurrent.LinkedBlockingQueue;

public class MainActivity extends AppCompatActivity {
    static { System.loadLibrary("cpprunner"); }

    private TextView consoleView;
    private ScrollView scrollView;
    private EditText inputBox;
    private final LinkedBlockingQueue<String> inputQueue = new LinkedBlockingQueue<>();

    public native void runCpp();

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);

        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setBackgroundColor(Color.parseColor("#0F172A"));
        root.setPadding(24, 24, 24, 24);

        scrollView = new ScrollView(this);
        LinearLayout.LayoutParams scrollParams = new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT, 0, 1.0f);
        scrollView.setLayoutParams(scrollParams);

        consoleView = new TextView(this);
        consoleView.setTextColor(Color.parseColor("#E2E8F0"));
        consoleView.setTypeface(Typeface.MONOSPACE);
        consoleView.setTextSize(15);
        scrollView.addView(consoleView);

        LinearLayout inputRow = new LinearLayout(this);
        inputRow.setOrientation(LinearLayout.HORIZONTAL);
        inputRow.setGravity(Gravity.CENTER_VERTICAL);
        inputRow.setPadding(0, 16, 0, 0);

        inputBox = new EditText(this);
        inputBox.setHint("Type input here...");
        inputBox.setHintTextColor(Color.GRAY);
        inputBox.setTextColor(Color.WHITE);
        inputBox.setBackgroundColor(Color.parseColor("#1E293B"));
        inputBox.setPadding(20, 20, 20, 20);
        inputBox.setInputType(InputType.TYPE_CLASS_TEXT);
        inputBox.setImeOptions(EditorInfo.IME_ACTION_SEND);
        LinearLayout.LayoutParams boxParams = new LinearLayout.LayoutParams(
                0, LinearLayout.LayoutParams.WRAP_CONTENT, 1.0f);
        inputBox.setLayoutParams(boxParams);

        Button sendBtn = new Button(this);
        sendBtn.setText("Send");
        sendBtn.setOnClickListener(v -> submitInput());

        inputBox.setOnEditorActionListener((v, actionId, event) -> {
            if (actionId == EditorInfo.IME_ACTION_SEND ||
                (event != null && event.getKeyCode() == KeyEvent.KEYCODE_ENTER && event.getAction() == KeyEvent.ACTION_DOWN)) {
                submitInput();
                return true;
            }
            return false;
        });

        inputRow.addView(inputBox);
        inputRow.addView(sendBtn);

        root.addView(scrollView);
        root.addView(inputRow);
        setContentView(root);

        new Thread(() -> {
            runCpp();
            appendOutput("\n--- Program Finished ---\n");
        }).start();
    }

    private void submitInput() {
        String txt = inputBox.getText().toString();
        inputBox.setText("");
        appendOutput(txt + "\n");
        inputQueue.offer(txt + "\n");
    }

    public void appendOutput(final String text) {
        runOnUiThread(() -> {
            consoleView.append(text);
            scrollView.post(() -> scrollView.fullScroll(ScrollView.FOCUS_DOWN));
        });
    }

    public String waitForInput() {
        try {
            return inputQueue.take();
        } catch (InterruptedException e) {
            return "";
        }
    }
}
