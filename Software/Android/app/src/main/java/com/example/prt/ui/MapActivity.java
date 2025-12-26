package com.example.prt.ui;

import android.os.Bundle;
import android.util.Log;

import androidx.appcompat.app.AppCompatActivity;

import com.example.prt.R;
import com.example.prt.module.WebSockets.WebSocketManager;
import com.example.prt.module.WebSockets.WebSocketMessage;
import com.tencent.tencentmap.mapsdk.maps.CameraUpdateFactory;
import com.tencent.tencentmap.mapsdk.maps.MapView;
import com.tencent.tencentmap.mapsdk.maps.TencentMap;
import com.tencent.tencentmap.mapsdk.maps.TencentMapInitializer;
import com.tencent.tencentmap.mapsdk.maps.model.LatLng;
import com.tencent.tencentmap.mapsdk.maps.model.Marker;
import com.tencent.tencentmap.mapsdk.maps.model.MarkerOptions;

import org.greenrobot.eventbus.EventBus;
import org.greenrobot.eventbus.Subscribe;
import org.greenrobot.eventbus.ThreadMode;
import org.json.JSONObject;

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

    // GPS位置标记
    private Marker robotMarker;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);

        // 初始化腾讯地图SDK（必须在setContentView之前调用）
        TencentMapInitializer.setAgreePrivacy(true);

        setContentView(R.layout.activity_map);

        // 获取MapView控件
        mapView = findViewById(R.id.mapView);

        // 注册EventBus接收位置消息
        EventBus.getDefault().register(this);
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
            tencentMap.setMapType(TencentMap.MAP_TYPE_NORMAL);
            Log.d(TAG, "腾讯地图初始化完成");
        }
    }

    /**
     * 接收WebSocket位置消息
     */
    @Subscribe(threadMode = ThreadMode.MAIN)
    public void onLocationMessage(WebSocketMessage message) {
        if (WebSocketMessage.TYPE_LOCATION.equals(message.getType())) {
            try {
                JSONObject json = new JSONObject(message.getData());
                double lat = json.getDouble("lat");
                double lng = json.getDouble("lng");
                updateRobotLocation(lat, lng);
            } catch (Exception e) {
                Log.e(TAG, "解析位置数据失败: " + e.getMessage());
            }
        }
    }

    /**
     * 更新GPS位置
     * 在地图上显示或移动GPS标记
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
                    .title("GPS位置");
            robotMarker = tencentMap.addMarker(options);

            // 移动地图视角到该位置，缩放级别15
            tencentMap.moveCamera(CameraUpdateFactory.newLatLngZoom(position, 15));
            Log.d(TAG, "创建GPS标记: " + latitude + ", " + longitude);
        } else {
            // 更新Marker位置
            robotMarker.setPosition(position);
            Log.d(TAG, "更新GPS位置: " + latitude + ", " + longitude);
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
        // 注销EventBus
        EventBus.getDefault().unregister(this);
        if (mapView != null) {
            mapView.onDestroy();
        }
        Log.d(TAG, "MapActivity销毁");
    }
}
