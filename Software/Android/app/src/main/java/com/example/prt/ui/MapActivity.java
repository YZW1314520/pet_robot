package com.example.prt.ui;

import android.os.Bundle;
import android.util.Log;

import androidx.appcompat.app.AppCompatActivity;

import com.example.prt.R;
import com.tencent.tencentmap.mapsdk.maps.MapView;
import com.tencent.tencentmap.mapsdk.maps.TencentMap;
import com.tencent.tencentmap.mapsdk.maps.TencentMapInitializer;

/**
 * 地图Activity - 显示腾讯地图
 *
 * 这个Activity专门用于展示地图功能
 * 包含地图的初始化和生命周期管理
 */
public class MapActivity extends AppCompatActivity {

    // 日志标签
    private static final String TAG = "MapActivity";

    // 地图视图控件
    private MapView mapView;

    // 腾讯地图对象，用于控制地图
    private TencentMap tencentMap;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);

        // 初始化腾讯地图SDK（必须在setContentView之前调用）
        TencentMapInitializer.setAgreePrivacy(true);

        setContentView(R.layout.activity_map);

        // 获取MapView控件
        mapView = findViewById(R.id.mapView);
    }

    /**
     * 初始化地图配置
     * 在onResume之后调用，确保MapView已准备好
     */
    private void initMapSettings() {
        if (tencentMap == null) {
            tencentMap = mapView.getMap();
        }
        if (tencentMap != null) {
            // 设置地图类型为普通地图
            tencentMap.setMapType(TencentMap.MAP_TYPE_NORMAL);
            Log.d(TAG, "腾讯地图初始化完成");
        }
    }

    // ========== 生命周期管理 ==========
    // 腾讯地图需要在Activity生命周期中正确管理MapView

    @Override
    protected void onStart() {
        super.onStart();
        if (mapView != null) {
            mapView.onStart();
        }
    }

    @Override
    protected void onResume() {
        super.onResume();
        if (mapView != null) {
            mapView.onResume();
            // 在onResume后初始化地图设置
            initMapSettings();
        }
    }

    @Override
    protected void onPause() {
        super.onPause();
        if (mapView != null) {
            mapView.onPause();
        }
    }

    @Override
    protected void onStop() {
        super.onStop();
        if (mapView != null) {
            mapView.onStop();
        }
    }

    @Override
    protected void onDestroy() {
        super.onDestroy();
        if (mapView != null) {
            mapView.onDestroy();
        }
        Log.d(TAG, "MapActivity销毁");
    }
}
