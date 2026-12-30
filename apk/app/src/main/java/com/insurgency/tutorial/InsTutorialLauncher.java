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

    public String getGameDataPath() {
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

    private static String listToString(File f) {
        String[] l = f.list();
        return l == null ? "NULL" : java.util.Arrays.toString(l);
    }

    private void diagStorage() {
        try {
            File ext = Environment.getExternalStorageDirectory();
            Log.i(TAG, "diag ext=" + ext + " list=" + listToString(ext));
            File and = new File(ext, "Android");
            Log.i(TAG, "diag android exists=" + and.exists() + " list=" + listToString(and));
            File data = new File(and, "data");
            Log.i(TAG, "diag data exists=" + data.exists() + " list=" + listToString(data));
            File self = new File(data, PKG);
            Log.i(TAG, "diag self exists=" + self.exists() + " list=" + listToString(self));
            File files = new File(self, "files");
            Log.i(TAG, "diag files exists=" + files.exists() + " list=" + listToString(files));
            File game = new File(files, GAME_DIR);
            Log.i(TAG, "diag game exists=" + game.exists() + " list=" + listToString(game));
            File gi = new File(game, "gameinfo.txt");
            Log.i(TAG, "diag gameinfo exists=" + gi.exists() + " len=" + gi.length());
            String rel = "0/Android/data/" + PKG + "/files/" + GAME_DIR + "/gameinfo.txt";
            String[] roots = {"/sdcard", "/storage/self/primary", "/mnt/user/0/emulated", "/mnt/installer/0/emulated", "/mnt/pass_through/0/emulated", "/storage/emulated"};
            for (String r : roots) {
                File f = new File(r, rel);
                Log.i(TAG, "diag probe " + f.getAbsolutePath() + " exists=" + f.exists() + " canRead=" + f.canRead());
            }
            File[] dirs = getExternalFilesDirs(null);
            if (dirs != null) {
                for (File d : dirs) Log.i(TAG, "diag extFilesDir " + d + " exists=" + (d != null && d.exists()));
            }
        } catch (Throwable t) {
            Log.e(TAG, "diag exception", t);
        }
    }

    private void launchGame() {
        String gamePath = getGameDataPath();
        diagStorage();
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
