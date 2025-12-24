package com.example.prt.ui;

import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.util.Log;

import androidx.appcompat.app.AppCompatActivity;

import com.example.prt.R;
import com.tencent.tencentmap.mapsdk.maps.CameraUpdateFactory;
import com.tencent.tencentmap.mapsdk.maps.MapView;
import com.tencent.tencentmap.mapsdk.maps.TencentMap;
import com.tencent.tencentmap.mapsdk.maps.TencentMapInitializer;
import com.tencent.tencentmap.mapsdk.maps.model.LatLng;
import com.tencent.tencentmap.mapsdk.maps.model.Marker;
import com.tencent.tencentmap.mapsdk.maps.model.MarkerOptions;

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

    // 机器人位置标记
    private Marker robotMarker;

    // 用于定时更新位置的Handler
    private Handler handler;

    // 模拟移动的测试坐标（北京天安门附近）
    private double[][] testLocations = {
            {39.908, 116.397},   // 天安门
            {39.909, 116.398},
            {39.910, 116.399},
            {39.911, 116.400},
            {39.912, 116.401},
            {39.911, 116.402},
            {39.910, 116.401},
            {39.909, 116.400}
    };
    private int currentLocationIndex = 0;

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

            // 启动模拟移动测试
            startSimulateMovement();
        }
    }

    /**
     * 启动模拟移动测试
     * 每隔1秒更新一次位置
     */
    private void startSimulateMovement() {
        handler = new Handler(Looper.getMainLooper());

        // 定时任务：每1秒更新一次位置
        Runnable moveTask = new Runnable() {
            @Override
            public void run() {
                // 获取当前测试坐标
                double lat = testLocations[currentLocationIndex][0];
                double lng = testLocations[currentLocationIndex][1];

                // 更新位置
                updateRobotLocation(lat, lng);

                // 移动到下一个坐标（循环）
                currentLocationIndex = (currentLocationIndex + 1) % testLocations.length;

                // 1秒后继续执行
                handler.postDelayed(this, 1000);
            }
        };

        // 立即开始
        handler.post(moveTask);
    }

    /**
     * 更新机器人位置
     * 在地图上显示或移动机器人标记
     *
     * @param latitude  纬度
     * @param longitude 经度
     */
    public void updateRobotLocation(double latitude, double longitude) {
        if (tencentMap == null) {
            Log.w(TAG, "地图未初始化，无法更新位置");
            return;
        }

        LatLng position = new LatLng(latitude, longitude);

        if (robotMarker == null) {
            // 首次创建Marker
            MarkerOptions options = new MarkerOptions(position)
                    .title("机器人位置");
            robotMarker = tencentMap.addMarker(options);

            // 移动地图视角到该位置，缩放级别15
            tencentMap.moveCamera(CameraUpdateFactory.newLatLngZoom(position, 15));
            Log.d(TAG, "创建机器人标记: " + latitude + ", " + longitude);
        } else {
            // 更新Marker位置
            robotMarker.setPosition(position);
            Log.d(TAG, "更新机器人位置: " + latitude + ", " + longitude);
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
        // 停止定时任务，避免内存泄漏
        if (handler != null) {
            handler.removeCallbacksAndMessages(null);
        }
        if (mapView != null) {
            mapView.onDestroy();
        }
        Log.d(TAG, "MapActivity销毁");
    }
}
