package com.textidor;

import android.app.NativeActivity;
import android.content.Intent;
import android.graphics.Color;
import android.graphics.Insets;
import android.os.Bundle;
import android.text.Editable;
import android.text.InputType;
import android.text.TextWatcher;
import android.util.Log;
import android.view.KeyEvent;
import android.view.View;
import android.view.ViewGroup;
import android.view.WindowInsets;
import android.view.inputmethod.EditorInfo;
import android.view.inputmethod.InputMethodManager;
import android.widget.EditText;

public class MainActivity extends NativeActivity {

    static { System.loadLibrary("textidor"); }

    private static final String TAG = "TextidorJava";
    private static final int REQ_OPEN = 1001;
    private static final int REQ_SAVE = 1002;

    private EditText inputProxy;
    private boolean  listenerActive = false;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);

        // Draw behind system bars — we handle the insets ourselves
        getWindow().setStatusBarColor(Color.TRANSPARENT);
        getWindow().setNavigationBarColor(Color.TRANSPARENT);
        getWindow().getDecorView().setSystemUiVisibility(
                View.SYSTEM_UI_FLAG_LAYOUT_STABLE
              | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
              | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION);

        setupInputProxy();
    }

    @Override
    public void onWindowFocusChanged(boolean hasFocus) {
        super.onWindowFocusChanged(hasFocus);
        if (hasFocus) readAndSendInsets();
    }

    private void readAndSendInsets() {
        WindowInsets wi = getWindow().getDecorView().getRootWindowInsets();
        if (wi == null) return;
        Insets sys = wi.getInsets(WindowInsets.Type.systemBars()
                                | WindowInsets.Type.displayCutout());
        Log.i(TAG, "Insets: top=" + sys.top + " bot=" + sys.bottom
                 + " l=" + sys.left + " r=" + sys.right);
        nativeSetInsets(sys.top, sys.bottom, sys.left, sys.right);
    }

    private void setupInputProxy() {
        inputProxy = new EditText(this) {
            @Override
            public boolean onKeyPreIme(int keyCode, KeyEvent event) {
                if (event.getAction() == KeyEvent.ACTION_DOWN)
                    nativeKey(keyCode, event.getMetaState());
                return true;
            }
        };
        inputProxy.setBackgroundColor(Color.TRANSPARENT);
        inputProxy.setTextColor(Color.TRANSPARENT);
        inputProxy.setCursorVisible(false);
        // TYPE_TEXT_VARIATION_FILTER disables autocorrect/suggestions in most IMEs
        inputProxy.setInputType(InputType.TYPE_CLASS_TEXT
                | InputType.TYPE_TEXT_VARIATION_FILTER
                | InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS
                | InputType.TYPE_TEXT_FLAG_MULTI_LINE);
        inputProxy.setImeOptions(EditorInfo.IME_FLAG_NO_EXTRACT_UI
                | EditorInfo.IME_FLAG_NO_FULLSCREEN
                | EditorInfo.IME_ACTION_NONE);

        // Set seed text BEFORE attaching the watcher so it doesn't fire nativeText
        inputProxy.setText(" ");
        inputProxy.setSelection(1);

        inputProxy.addTextChangedListener(new TextWatcher() {
            private String prev = " ";

            @Override public void beforeTextChanged(CharSequence s, int a, int b, int c) {
                prev = s.toString();
            }
            @Override public void onTextChanged(CharSequence s, int start, int before, int count) {}
            @Override public void afterTextChanged(Editable s) {
                if (!listenerActive) return;
                String now = s.toString();
                if (now.length() > prev.length()) {
                    String added = now.substring(prev.length());
                    for (int i = 0; i < added.length(); i++) {
                        int cp = added.charAt(i);
                        if (cp == '\n') nativeKey(66 /* KEYCODE_ENTER */, 0);
                        else if (cp == '\t') nativeKey(61 /* KEYCODE_TAB */, 0);
                        else if (cp >= 32 && cp <= 255) nativeChar(cp);
                        // characters outside Latin-1 (e.g. emoji, CJK) are skipped
                    }
                } else if (now.length() < prev.length()) {
                    int removed = prev.length() - now.length();
                    for (int i = 0; i < removed; i++)
                        nativeKey(67 /* KEYCODE_DEL */, 0);
                }
                prev = now;
                // Keep a seed char so backspace always generates a DEL event
                if (s.length() == 0) {
                    listenerActive = false;
                    s.append(" ");
                    inputProxy.setSelection(1);
                    prev = " ";
                    listenerActive = true;
                }
            }
        });

        ViewGroup decorView = (ViewGroup) getWindow().getDecorView();
        decorView.addView(inputProxy, new ViewGroup.LayoutParams(1, 1));

        // Insets via listener (fires on layout changes)
        decorView.setOnApplyWindowInsetsListener((v, insets) -> {
            Insets sys = insets.getInsets(WindowInsets.Type.systemBars()
                                        | WindowInsets.Type.displayCutout());
            Log.i(TAG, "ApplyInsets: top=" + sys.top + " bot=" + sys.bottom);
            nativeSetInsets(sys.top, sys.bottom, sys.left, sys.right);
            return insets;
        });
        decorView.requestApplyInsets();
    }

    /** Called from C++ on every tap. */
    public void showKeyboard() {
        listenerActive = true;
        inputProxy.post(() -> {
            inputProxy.requestFocus();
            InputMethodManager imm = getSystemService(InputMethodManager.class);
            imm.showSoftInput(inputProxy, InputMethodManager.SHOW_FORCED);
        });
    }

    /** Called from C++ on back-button press. */
    public void hideKeyboard() {
        listenerActive = false;
        inputProxy.post(() -> {
            InputMethodManager imm = getSystemService(InputMethodManager.class);
            imm.hideSoftInputFromWindow(inputProxy.getWindowToken(), 0);
            inputProxy.clearFocus();
        });
    }

    @Override
    protected void onActivityResult(int requestCode, int resultCode, Intent data) {
        super.onActivityResult(requestCode, resultCode, data);
        if (resultCode != RESULT_OK || data == null) return;
        String uri = data.getData().toString();
        if (requestCode == REQ_OPEN)      nativeOnOpenResult(uri);
        else if (requestCode == REQ_SAVE) nativeOnSaveResult(uri);
    }

    public void startOpenIntent(Intent i) { startActivityForResult(i, REQ_OPEN); }
    public void startSaveIntent(Intent i)  { startActivityForResult(i, REQ_SAVE); }

    private native void nativeOnOpenResult(String uri);
    private native void nativeOnSaveResult(String uri);
    /** Single Latin-1 codepoint (32–255) */
    private native void nativeChar(int codepoint);
    private native void nativeKey(int keyCode, int metaState);
    private native void nativeSetInsets(int top, int bottom, int left, int right);
}
