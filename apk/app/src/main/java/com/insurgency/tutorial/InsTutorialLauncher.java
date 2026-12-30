package com.insurgency.tutorial;

import android.Manifest;
import android.app.Activity;
import android.content.Intent;
import android.content.SharedPreferences;
import android.content.pm.PackageManager;
import android.os.Build;
import android.os.Bundle;
import android.os.Environment;
import android.util.Log;
import android.widget.TextView;
import android.widget.Toast;

import org.libsdl.app.SDLActivity;

import java.io.File;

/**
 * One-tap launcher for the Insurgency tutorial build.
 *
 * It configures the srceng-android SharedPreferences ("mod") and passes the
 * gamedir/argv extras consumed by ValveActivity2.initNatives(), then hands off
 * to org.libsdl.app.SDLActivity which loads libSDL2.so + liblauncher.so and
 * calls LauncherMainAndroid().
 */
public class InsTutorialLauncher extends Activity {
    private static final String TAG = "InsTutorialLauncher";
    private static final String PKG = "com.insurgency.tutorial";
    private static final String GAME_DIR = "insurgency";
    private static final String GAME_ARGS = "+map training +exec ins_tutorial.cfg -console";
    private static final int REQ_AUDIO = 73;

    public static String getGameDataPath() {
        // getExternalFilesDir(null) is the storage API that scoped storage
        // guarantees is readable/writable by this app without runtime
        // permissions; a hand-built /storage/emulated/0/... string can be
        // blocked on newer Android releases (seen on Android 16).
        File dir = getExternalFilesDir(null);
        if (dir != null) return dir.getAbsolutePath();
        File external = Environment.getExternalStorageDirectory();
        return external != null ? external.getPath() + "/Android/data/" + PKG + "/files" : "/sdcard/Android/data/" + PKG + "/files";
    }

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        TextView tv = new TextView(this);
        tv.setText("Starting Insurgency Tutorial...");
        tv.setPadding(32, 32, 32, 32);
        setContentView(tv);

        if (Build.VERSION.SDK_INT >= 23) {
            if (checkSelfPermission(Manifest.permission.RECORD_AUDIO) != PackageManager.PERMISSION_GRANTED) {
                requestPermissions(new String[]{Manifest.permission.RECORD_AUDIO}, REQ_AUDIO);
                return;
            }
        }
        launchGame();
    }

    @Override
    public void onRequestPermissionsResult(int requestCode, String[] permissions, int[] grantResults) {
        if (requestCode == REQ_AUDIO) {
            launchGame();
        } else {
            super.onRequestPermissionsResult(requestCode, permissions, grantResults);
        }
    }

    private void launchGame() {
        String gamePath = getGameDataPath();
        File gameInfo = new File(gamePath, GAME_DIR + "/gameinfo.txt");
        Log.i(TAG, "checking gameinfo: " + gameInfo.getAbsolutePath()
                + " exists=" + gameInfo.exists() + " isFile=" + gameInfo.isFile()
                + " canRead=" + gameInfo.canRead()
                + " extState=" + Environment.getExternalStorageState());
        if (!gameInfo.isFile()) {
            String msg = "Game data not found: " + gameInfo.getAbsolutePath()
                    + "\nRun install_data.sh / install_data.bat first.";
            Log.e(TAG, msg);
            Toast.makeText(this, msg, Toast.LENGTH_LONG).show();
            return;
        }

        SharedPreferences.Editor prefs = getSharedPreferences("mod", MODE_PRIVATE).edit();
        prefs.putString("gamepath", gamePath);
        prefs.putString("argv", GAME_ARGS);
        prefs.putString("env", "LIBGL_USEVBO=0");
        prefs.putBoolean("rodir", true);
        prefs.commit();

        Log.i(TAG, "VALVE_GAME_PATH=" + gamePath);
        Log.i(TAG, "argv=-game " + GAME_DIR + " " + GAME_ARGS);

        Intent intent = new Intent(this, SDLActivity.class);
        intent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
        intent.putExtra("gamedir", GAME_DIR);
        intent.putExtra("argv", GAME_ARGS);
        startActivity(intent);
        finish();
    }
}
